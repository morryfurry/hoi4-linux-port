// accel_zlib.cpp — zlib-ng 无缝桥实现。
// 关键点：zlib 的 z_stream 与 zlib-ng 的 zng_stream 不是同一 ABI（112 vs 104 字节，
// adler 偏移 96 vs 92），不能直接强转；这里用 ZBox 保存 zng_stream，把调用方 z_stream
// 的 state 字段当作不透明指针指向 ZBox，每次进入/离开时逐字段同步。
#include "accel_zlib.h"

#include <dlfcn.h>

#include <atomic>
#include <cstdint>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <zlib-ng.h>

#include "hook_x64.h"
#include "proc_guard.h"

namespace lp {
namespace {

// 与 zlib（1.2.8+）的 z_stream 布局逐字段一致；不用包含 zlib.h，避免与 zlib-ng.h 的
// in_func 等 typedef 冲突。
struct ZStream {
    const unsigned char* next_in;
    unsigned int         avail_in;
    unsigned long        total_in;
    unsigned char*       next_out;
    unsigned int         avail_out;
    unsigned long        total_out;
    const char*          msg;
    void*                state;
    void* (*zalloc)(void*, unsigned int, unsigned int);
    void (*zfree)(void*, void*);
    void*                opaque;
    int                  data_type;
    unsigned long        adler;
    unsigned long        reserved;
};
static_assert(sizeof(ZStream) == 112, "z_stream ABI size");
static_assert(offsetof(ZStream, next_in) == 0, "next_in");
static_assert(offsetof(ZStream, avail_in) == 8, "avail_in");
static_assert(offsetof(ZStream, total_in) == 16, "total_in");
static_assert(offsetof(ZStream, next_out) == 24, "next_out");
static_assert(offsetof(ZStream, avail_out) == 32, "avail_out");
static_assert(offsetof(ZStream, total_out) == 40, "total_out");
static_assert(offsetof(ZStream, msg) == 48, "msg");
static_assert(offsetof(ZStream, state) == 56, "state");
static_assert(offsetof(ZStream, zalloc) == 64, "zalloc");
static_assert(offsetof(ZStream, zfree) == 72, "zfree");
static_assert(offsetof(ZStream, opaque) == 80, "opaque");
static_assert(offsetof(ZStream, data_type) == 88, "data_type");
static_assert(offsetof(ZStream, adler) == 96, "adler");
static_assert(offsetof(ZStream, reserved) == 104, "reserved");

struct ZBox {
    zng_stream zs;
    int        kind;  // 1 = deflate, 2 = inflate
};

// ---- zlib-ng 函数指针 ----
void* g_zng = nullptr;
int32_t (*p_deflateInit2)(zng_stream*, int32_t, int32_t, int32_t, int32_t, int32_t) = nullptr;
int32_t (*p_deflate)(zng_stream*, int32_t) = nullptr;
int32_t (*p_deflateEnd)(zng_stream*) = nullptr;
int32_t (*p_deflateReset)(zng_stream*) = nullptr;
int32_t (*p_deflateResetKeep)(zng_stream*) = nullptr;
int32_t (*p_deflateParams)(zng_stream*, int32_t, int32_t) = nullptr;
int32_t (*p_deflateTune)(zng_stream*, int32_t, int32_t, int32_t, int32_t) = nullptr;
unsigned long (*p_deflateBound)(zng_stream*, unsigned long) = nullptr;
int32_t (*p_deflatePending)(zng_stream*, uint32_t*, int32_t*) = nullptr;
int32_t (*p_deflatePrime)(zng_stream*, int32_t, int32_t) = nullptr;
int32_t (*p_deflateSetDictionary)(zng_stream*, const uint8_t*, uint32_t) = nullptr;
int32_t (*p_deflateGetDictionary)(zng_stream*, uint8_t*, uint32_t*) = nullptr;
int32_t (*p_deflateCopy)(zng_stream*, zng_stream*) = nullptr;

int32_t (*p_inflateInit2)(zng_stream*, int32_t) = nullptr;
int32_t (*p_inflate)(zng_stream*, int32_t) = nullptr;
int32_t (*p_inflateEnd)(zng_stream*) = nullptr;
int32_t (*p_inflateReset)(zng_stream*) = nullptr;
int32_t (*p_inflateReset2)(zng_stream*, int32_t) = nullptr;
int32_t (*p_inflateResetKeep)(zng_stream*) = nullptr;
int32_t (*p_inflateSetDictionary)(zng_stream*, const uint8_t*, uint32_t) = nullptr;
int32_t (*p_inflateGetDictionary)(zng_stream*, uint8_t*, uint32_t*) = nullptr;
int32_t (*p_inflateSync)(zng_stream*) = nullptr;
int32_t (*p_inflateSyncPoint)(zng_stream*) = nullptr;
long (*p_inflateMark)(zng_stream*) = nullptr;
int32_t (*p_inflatePrime)(zng_stream*, int32_t, int32_t) = nullptr;
int32_t (*p_inflateUndermine)(zng_stream*, int32_t) = nullptr;
int32_t (*p_inflateCopy)(zng_stream*, zng_stream*) = nullptr;

uint32_t (*p_crc32)(uint32_t, const uint8_t*, uint32_t) = nullptr;
uint32_t (*p_crc32_z)(uint32_t, const uint8_t*, size_t) = nullptr;
uint32_t (*p_crc32_combine)(uint32_t, uint32_t, z_off64_t) = nullptr;
uint32_t (*p_adler32)(uint32_t, const uint8_t*, uint32_t) = nullptr;
uint32_t (*p_adler32_z)(uint32_t, const uint8_t*, size_t) = nullptr;
uint32_t (*p_adler32_combine)(uint32_t, uint32_t, z_off64_t) = nullptr;

// 已装钩子（必须常驻）
Hook g_hooks[64];
int  g_hook_count = 0;
bool g_loaded = false;

bool Sym(void* lib, const char* name, void** out) {
    void* s = dlsym(lib, name);
    if (!s) return false;
    *out = s;
    return true;
}

bool LoadZlibNg() {
    if (g_loaded) return true;
    if (!g_zng) {
        g_zng = dlopen("libz-ng.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!g_zng) g_zng = dlopen("libz-ng.so", RTLD_NOW | RTLD_LOCAL);
    }
    if (!g_zng) {
        LogLine("[zlib] libz-ng.so.2 not found: %s", dlerror());
        return false;
    }
    bool ok = true;
    ok &= Sym(g_zng, "zng_deflateInit2", (void**)&p_deflateInit2);
    ok &= Sym(g_zng, "zng_deflate", (void**)&p_deflate);
    ok &= Sym(g_zng, "zng_deflateEnd", (void**)&p_deflateEnd);
    ok &= Sym(g_zng, "zng_deflateReset", (void**)&p_deflateReset);
    ok &= Sym(g_zng, "zng_deflateResetKeep", (void**)&p_deflateResetKeep);
    ok &= Sym(g_zng, "zng_deflateParams", (void**)&p_deflateParams);
    ok &= Sym(g_zng, "zng_deflateTune", (void**)&p_deflateTune);
    ok &= Sym(g_zng, "zng_deflateBound", (void**)&p_deflateBound);
    ok &= Sym(g_zng, "zng_deflatePending", (void**)&p_deflatePending);
    ok &= Sym(g_zng, "zng_deflatePrime", (void**)&p_deflatePrime);
    ok &= Sym(g_zng, "zng_deflateSetDictionary", (void**)&p_deflateSetDictionary);
    ok &= Sym(g_zng, "zng_deflateGetDictionary", (void**)&p_deflateGetDictionary);
    ok &= Sym(g_zng, "zng_deflateCopy", (void**)&p_deflateCopy);
    ok &= Sym(g_zng, "zng_inflateInit2", (void**)&p_inflateInit2);
    ok &= Sym(g_zng, "zng_inflate", (void**)&p_inflate);
    ok &= Sym(g_zng, "zng_inflateEnd", (void**)&p_inflateEnd);
    ok &= Sym(g_zng, "zng_inflateReset", (void**)&p_inflateReset);
    ok &= Sym(g_zng, "zng_inflateReset2", (void**)&p_inflateReset2);
    ok &= Sym(g_zng, "zng_inflateResetKeep", (void**)&p_inflateResetKeep);
    ok &= Sym(g_zng, "zng_inflateSetDictionary", (void**)&p_inflateSetDictionary);
    ok &= Sym(g_zng, "zng_inflateGetDictionary", (void**)&p_inflateGetDictionary);
    ok &= Sym(g_zng, "zng_inflateSync", (void**)&p_inflateSync);
    ok &= Sym(g_zng, "zng_inflateSyncPoint", (void**)&p_inflateSyncPoint);
    ok &= Sym(g_zng, "zng_inflateMark", (void**)&p_inflateMark);
    ok &= Sym(g_zng, "zng_inflatePrime", (void**)&p_inflatePrime);
    ok &= Sym(g_zng, "zng_inflateUndermine", (void**)&p_inflateUndermine);
    ok &= Sym(g_zng, "zng_inflateCopy", (void**)&p_inflateCopy);
    ok &= Sym(g_zng, "zng_crc32", (void**)&p_crc32);
    ok &= Sym(g_zng, "zng_crc32_z", (void**)&p_crc32_z);
    ok &= Sym(g_zng, "zng_crc32_combine", (void**)&p_crc32_combine);
    ok &= Sym(g_zng, "zng_adler32", (void**)&p_adler32);
    ok &= Sym(g_zng, "zng_adler32_z", (void**)&p_adler32_z);
    ok &= Sym(g_zng, "zng_adler32_combine", (void**)&p_adler32_combine);
    if (!ok) {
        LogLine("[zlib] libz-ng symbol set incomplete");
        return false;
    }
    g_loaded = true;
    return true;
}

inline ZBox* BoxOf(ZStream* s) { return s ? static_cast<ZBox*>(s->state) : nullptr; }

inline void SyncIn(ZStream* s, zng_stream& z) {
    z.next_in = const_cast<uint8_t*>(s->next_in);
    z.avail_in = s->avail_in;
    z.total_in = s->total_in;
    z.next_out = s->next_out;
    z.avail_out = s->avail_out;
    z.total_out = s->total_out;
    z.msg = s->msg;
    z.data_type = s->data_type;
    z.adler = static_cast<uint32_t>(s->adler);
}

inline void SyncOut(ZStream* s, const zng_stream& z) {
    s->next_in = z.next_in;
    s->avail_in = z.avail_in;
    s->total_in = static_cast<unsigned long>(z.total_in);
    s->next_out = z.next_out;
    s->avail_out = z.avail_out;
    s->total_out = static_cast<unsigned long>(z.total_out);
    s->msg = z.msg;
    s->data_type = z.data_type;
    s->adler = static_cast<unsigned long>(z.adler);
}

ZBox* NewBox(ZStream* s, int kind) {
    ZBox* b = static_cast<ZBox*>(std::calloc(1, sizeof(ZBox)));
    if (!b) return nullptr;
    b->kind = kind;
    b->zs.zalloc = reinterpret_cast<alloc_func>(s->zalloc);
    b->zs.zfree = reinterpret_cast<free_func>(s->zfree);
    b->zs.opaque = s->opaque;
    SyncIn(s, b->zs);
    return b;
}


// ---- 命中计数（每条 shim 入口自增，dump 用来看真实调用量） ----
enum ZHitId : int {
    ZH_crc32,
    ZH_crc32_z,
    ZH_crc32_combine,
    ZH_adler32,
    ZH_adler32_z,
    ZH_adler32_combine,
    ZH_deflateInit,
    ZH_deflateInit2,
    ZH_deflate,
    ZH_deflateEnd,
    ZH_deflateReset,
    ZH_deflateResetKeep,
    ZH_deflateParams,
    ZH_deflateTune,
    ZH_deflateBound,
    ZH_deflatePending,
    ZH_deflatePrime,
    ZH_deflateSetDictionary,
    ZH_deflateGetDictionary,
    ZH_deflateCopy,
    ZH_inflateInit,
    ZH_inflateInit2,
    ZH_inflate,
    ZH_inflateEnd,
    ZH_inflateReset,
    ZH_inflateReset2,
    ZH_inflateResetKeep,
    ZH_inflateSetDictionary,
    ZH_inflateGetDictionary,
    ZH_inflateSync,
    ZH_inflateSyncPoint,
    ZH_inflateMark,
    ZH_inflatePrime,
    ZH_inflateUndermine,
    ZH_inflateCopy,
    ZH_COUNT
};
const char* const kZHitNames[ZH_COUNT] = {
    "crc32",
    "crc32_z",
    "crc32_combine",
    "adler32",
    "adler32_z",
    "adler32_combine",
    "deflateInit",
    "deflateInit2",
    "deflate",
    "deflateEnd",
    "deflateReset",
    "deflateResetKeep",
    "deflateParams",
    "deflateTune",
    "deflateBound",
    "deflatePending",
    "deflatePrime",
    "deflateSetDictionary",
    "deflateGetDictionary",
    "deflateCopy",
    "inflateInit",
    "inflateInit2",
    "inflate",
    "inflateEnd",
    "inflateReset",
    "inflateReset2",
    "inflateResetKeep",
    "inflateSetDictionary",
    "inflateGetDictionary",
    "inflateSync",
    "inflateSyncPoint",
    "inflateMark",
    "inflatePrime",
    "inflateUndermine",
    "inflateCopy"
};
std::atomic<uint64_t> g_zhits[ZH_COUNT];

inline void Hit(ZHitId id) {
    g_zhits[id].fetch_add(1, std::memory_order_relaxed);
}

// ---------------- 哈希部 ----------------
unsigned long ShimCrc32(unsigned long crc, const unsigned char* buf, unsigned int len) {
    Hit(ZH_crc32);
    return p_crc32(static_cast<uint32_t>(crc), buf, len);
}
unsigned long ShimCrc32Z(unsigned long crc, const unsigned char* buf, size_t len) {
    Hit(ZH_crc32_z);
    return p_crc32_z(static_cast<uint32_t>(crc), buf, len);
}
unsigned long ShimAdler32(unsigned long a, const unsigned char* buf, unsigned int len) {
    Hit(ZH_adler32);
    return p_adler32(static_cast<uint32_t>(a), buf, len);
}
unsigned long ShimAdler32Z(unsigned long a, const unsigned char* buf, size_t len) {
    Hit(ZH_adler32_z);
    return p_adler32_z(static_cast<uint32_t>(a), buf, len);
}
unsigned long ShimCrc32Combine(unsigned long c1, unsigned long c2, long len2) {
    Hit(ZH_crc32_combine);
    return p_crc32_combine(static_cast<uint32_t>(c1), static_cast<uint32_t>(c2), len2);
}
unsigned long ShimAdler32Combine(unsigned long a1, unsigned long a2, long len2) {
    Hit(ZH_adler32_combine);
    return p_adler32_combine(static_cast<uint32_t>(a1), static_cast<uint32_t>(a2), len2);
}

// ---------------- 流式部 ----------------
int DeflateInit2Impl(ZStream* s, int level, int method, int windowBits, int memLevel,
                       int strategy) {
    if (!s) return -2;  // Z_STREAM_ERROR
    ZBox* b = NewBox(s, 1);
    if (!b) return -4;  // Z_MEM_ERROR
    const int32_t rc = p_deflateInit2(&b->zs, level, method, windowBits, memLevel, strategy);
    if (rc != 0) {
        std::free(b);
        return rc;
    }
    s->state = b;
    SyncOut(s, b->zs);
    return rc;
}
int ShimDeflateInit2(ZStream* s, int level, int method, int windowBits, int memLevel,
                     int strategy) {
    Hit(ZH_deflateInit2);
    return DeflateInit2Impl(s, level, method, windowBits, memLevel, strategy);
}

int ShimDeflateInit(ZStream* s, int level) {
    Hit(ZH_deflateInit);
    return DeflateInit2Impl(s, level, 8 /*Z_DEFLATED*/, 15, 8, 0);
}
int ShimDeflate(ZStream* s, int flush) {
    Hit(ZH_deflate);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflate(&b->zs, flush);
    SyncOut(s, b->zs);
    return rc;
}
int ShimDeflateEnd(ZStream* s) {
    Hit(ZH_deflateEnd);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflateEnd(&b->zs);
    std::free(b);
    s->state = nullptr;
    return rc;
}
int ShimDeflateReset(ZStream* s) {
    Hit(ZH_deflateReset);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflateReset(&b->zs);
    SyncOut(s, b->zs);
    return rc;
}
int ShimDeflateResetKeep(ZStream* s) {
    Hit(ZH_deflateResetKeep);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflateResetKeep(&b->zs);
    SyncOut(s, b->zs);
    return rc;
}
int ShimDeflateParams(ZStream* s, int level, int strategy) {
    Hit(ZH_deflateParams);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflateParams(&b->zs, level, strategy);
    SyncOut(s, b->zs);
    return rc;
}
int ShimDeflateTune(ZStream* s, int good, int maxLazy, int niceLength, int maxChain) {
    Hit(ZH_deflateTune);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    const int32_t rc = p_deflateTune(&b->zs, good, maxLazy, niceLength, maxChain);
    return rc;
}
unsigned long ShimDeflateBound(ZStream* s, unsigned long sourceLen) {
    Hit(ZH_deflateBound);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) {
        // 与 zlib deflateBound 的 null-state 回退一致
        return sourceLen + (sourceLen >> 12) + (sourceLen >> 14) + (sourceLen >> 25) + 13;
    }
    return p_deflateBound(&b->zs, sourceLen);
}
int ShimDeflatePending(ZStream* s, unsigned* pending, int* bits) {
    Hit(ZH_deflatePending);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    uint32_t p = 0;
    int32_t  bt = 0;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflatePending(&b->zs, pending ? &p : nullptr, bits ? &bt : nullptr);
    SyncOut(s, b->zs);
    if (pending) *pending = p;
    if (bits) *bits = bt;
    return rc;
}
int ShimDeflatePrime(ZStream* s, int bits, int value) {
    Hit(ZH_deflatePrime);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    return p_deflatePrime(&b->zs, bits, value);
}
int ShimDeflateSetDictionary(ZStream* s, const unsigned char* dict, unsigned int len) {
    Hit(ZH_deflateSetDictionary);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_deflateSetDictionary(&b->zs, dict, len);
    SyncOut(s, b->zs);
    return rc;
}
int ShimDeflateGetDictionary(ZStream* s, unsigned char* dict, unsigned int* len) {
    Hit(ZH_deflateGetDictionary);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 1) return -2;
    uint32_t l = len ? *len : 0;
    const int32_t rc = p_deflateGetDictionary(&b->zs, dict, len ? &l : nullptr);
    if (len) *len = l;
    return rc;
}
int ShimDeflateCopy(ZStream* dest, ZStream* src) {
    Hit(ZH_deflateCopy);
    if (!dest || !src) return -2;
    ZBox* sb = BoxOf(src);
    if (!sb || sb->kind != 1) return -2;
    ZBox* db = static_cast<ZBox*>(std::calloc(1, sizeof(ZBox)));
    if (!db) return -4;
    db->kind = 1;
    SyncIn(src, sb->zs);
    const int32_t rc = p_deflateCopy(&db->zs, &sb->zs);
    if (rc != 0) {
        std::free(db);
        return rc;
    }
    dest->state = db;
    SyncOut(dest, db->zs);
    return rc;
}

int InflateInit2Impl(ZStream* s, int windowBits) {
    if (!s) return -2;
    ZBox* b = NewBox(s, 2);
    if (!b) return -4;
    const int32_t rc = p_inflateInit2(&b->zs, windowBits);
    if (rc != 0) {
        std::free(b);
        return rc;
    }
    s->state = b;
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateInit2(ZStream* s, int windowBits) {
    Hit(ZH_inflateInit2);
    return InflateInit2Impl(s, windowBits);
}

int ShimInflateInit(ZStream* s) {
    Hit(ZH_inflateInit);
    return InflateInit2Impl(s, 15);
}
int ShimInflate(ZStream* s, int flush) {
    Hit(ZH_inflate);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflate(&b->zs, flush);
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateEnd(ZStream* s) {
    Hit(ZH_inflateEnd);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflateEnd(&b->zs);
    std::free(b);
    s->state = nullptr;
    return rc;
}
int ShimInflateReset(ZStream* s) {
    Hit(ZH_inflateReset);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflateReset(&b->zs);
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateReset2(ZStream* s, int windowBits) {
    Hit(ZH_inflateReset2);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflateReset2(&b->zs, windowBits);
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateResetKeep(ZStream* s) {
    Hit(ZH_inflateResetKeep);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflateResetKeep(&b->zs);
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateSetDictionary(ZStream* s, const unsigned char* dict, unsigned int len) {
    Hit(ZH_inflateSetDictionary);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflateSetDictionary(&b->zs, dict, len);
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateGetDictionary(ZStream* s, unsigned char* dict, unsigned int* len) {
    Hit(ZH_inflateGetDictionary);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    uint32_t l = len ? *len : 0;
    const int32_t rc = p_inflateGetDictionary(&b->zs, dict, len ? &l : nullptr);
    if (len) *len = l;
    return rc;
}
int ShimInflateSync(ZStream* s) {
    Hit(ZH_inflateSync);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    SyncIn(s, b->zs);
    const int32_t rc = p_inflateSync(&b->zs);
    SyncOut(s, b->zs);
    return rc;
}
int ShimInflateSyncPoint(ZStream* s) {
    Hit(ZH_inflateSyncPoint);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    return p_inflateSyncPoint(&b->zs);
}
long ShimInflateMark(ZStream* s) {
    Hit(ZH_inflateMark);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return 0;
    return p_inflateMark(&b->zs);
}
int ShimInflatePrime(ZStream* s, int bits, int value) {
    Hit(ZH_inflatePrime);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    return p_inflatePrime(&b->zs, bits, value);
}
int ShimInflateUndermine(ZStream* s, int subvert) {
    Hit(ZH_inflateUndermine);
    ZBox* b = BoxOf(s);
    if (!b || b->kind != 2) return -2;
    return p_inflateUndermine(&b->zs, subvert);
}
int ShimInflateCopy(ZStream* dest, ZStream* src) {
    Hit(ZH_inflateCopy);
    if (!dest || !src) return -2;
    ZBox* sb = BoxOf(src);
    if (!sb || sb->kind != 2) return -2;
    ZBox* db = static_cast<ZBox*>(std::calloc(1, sizeof(ZBox)));
    if (!db) return -4;
    db->kind = 2;
    SyncIn(src, sb->zs);
    const int32_t rc = p_inflateCopy(&db->zs, &sb->zs);
    if (rc != 0) {
        std::free(db);
        return rc;
    }
    dest->state = db;
    SyncOut(dest, db->zs);
    return rc;
}

int PatchOne(const char* name, void* detour) {
    if (g_hook_count >= 64) return 0;
    void* target = dlsym(RTLD_DEFAULT, name);
    if (!target) {
        LogLine("[zlib] host symbol not found: %s", name);
        return 0;
    }
    Hook h;
    const char* err = nullptr;
    if (!InstallHook(target, detour, h, &err)) {
        LogLine("[zlib] hook %s @%p failed: %s", name, target, err ? err : "?");
        return 0;
    }
    g_hooks[g_hook_count++] = h;
    LogLine("[zlib] hooked %s @%p saved=%zu", name, target, h.saved_len);
    return 1;
}

}  // namespace

bool ZlibNgLoaded() { return g_loaded; }

uint64_t ZlibBridgeTotalHits() {
    uint64_t t = 0;
    for (int i = 0; i < ZH_COUNT; ++i) t += g_zhits[i].load(std::memory_order_relaxed);
    return t;
}

void ZlibBridgeDumpHits() {
    LogLine("[zlibhits] total=%llu", static_cast<unsigned long long>(ZlibBridgeTotalHits()));
    for (int i = 0; i < ZH_COUNT; ++i) {
        const uint64_t n = g_zhits[i].load(std::memory_order_relaxed);
        if (n) LogLine("[zlibhits] %-24s %llu", kZHitNames[i], static_cast<unsigned long long>(n));
    }
}

void ZlibBridgeResetForTest() {
    for (int i = 0; i < g_hook_count; ++i) RemoveHook(g_hooks[i]);
    g_hook_count = 0;
}

int InitZlibBridge(const ZlibBridgeOptions& opt) {
    if (!LoadZlibNg()) return 0;
    int n = 0;
    if (opt.hash) {
        n += PatchOne("crc32", reinterpret_cast<void*>(&ShimCrc32));
        n += PatchOne("crc32_z", reinterpret_cast<void*>(&ShimCrc32Z));
        n += PatchOne("crc32_combine", reinterpret_cast<void*>(&ShimCrc32Combine));
        n += PatchOne("adler32", reinterpret_cast<void*>(&ShimAdler32));
        n += PatchOne("adler32_z", reinterpret_cast<void*>(&ShimAdler32Z));
        n += PatchOne("adler32_combine", reinterpret_cast<void*>(&ShimAdler32Combine));
    }
    if (opt.stream) {
        n += PatchOne("deflateInit_", reinterpret_cast<void*>(&ShimDeflateInit));
        n += PatchOne("deflateInit2_", reinterpret_cast<void*>(&ShimDeflateInit2));
        n += PatchOne("deflate", reinterpret_cast<void*>(&ShimDeflate));
        n += PatchOne("deflateEnd", reinterpret_cast<void*>(&ShimDeflateEnd));
        n += PatchOne("deflateReset", reinterpret_cast<void*>(&ShimDeflateReset));
        n += PatchOne("deflateResetKeep", reinterpret_cast<void*>(&ShimDeflateResetKeep));
        n += PatchOne("deflateParams", reinterpret_cast<void*>(&ShimDeflateParams));
        n += PatchOne("deflateTune", reinterpret_cast<void*>(&ShimDeflateTune));
        n += PatchOne("deflateBound", reinterpret_cast<void*>(&ShimDeflateBound));
        n += PatchOne("deflatePending", reinterpret_cast<void*>(&ShimDeflatePending));
        n += PatchOne("deflatePrime", reinterpret_cast<void*>(&ShimDeflatePrime));
        n += PatchOne("deflateSetDictionary", reinterpret_cast<void*>(&ShimDeflateSetDictionary));
        n += PatchOne("deflateGetDictionary", reinterpret_cast<void*>(&ShimDeflateGetDictionary));
        n += PatchOne("deflateCopy", reinterpret_cast<void*>(&ShimDeflateCopy));
        n += PatchOne("inflateInit_", reinterpret_cast<void*>(&ShimInflateInit));
        n += PatchOne("inflateInit2_", reinterpret_cast<void*>(&ShimInflateInit2));
        n += PatchOne("inflate", reinterpret_cast<void*>(&ShimInflate));
        n += PatchOne("inflateEnd", reinterpret_cast<void*>(&ShimInflateEnd));
        n += PatchOne("inflateReset", reinterpret_cast<void*>(&ShimInflateReset));
        n += PatchOne("inflateReset2", reinterpret_cast<void*>(&ShimInflateReset2));
        n += PatchOne("inflateResetKeep", reinterpret_cast<void*>(&ShimInflateResetKeep));
        n += PatchOne("inflateSetDictionary", reinterpret_cast<void*>(&ShimInflateSetDictionary));
        n += PatchOne("inflateGetDictionary", reinterpret_cast<void*>(&ShimInflateGetDictionary));
        n += PatchOne("inflateSync", reinterpret_cast<void*>(&ShimInflateSync));
        n += PatchOne("inflateSyncPoint", reinterpret_cast<void*>(&ShimInflateSyncPoint));
        n += PatchOne("inflateMark", reinterpret_cast<void*>(&ShimInflateMark));
        n += PatchOne("inflatePrime", reinterpret_cast<void*>(&ShimInflatePrime));
        n += PatchOne("inflateUndermine", reinterpret_cast<void*>(&ShimInflateUndermine));
        n += PatchOne("inflateCopy", reinterpret_cast<void*>(&ShimInflateCopy));
    }
    LogLine("[zlib] bridge ready hooks=%d stream=%d hash=%d", n, opt.stream ? 1 : 0,
            opt.hash ? 1 : 0);
    return n;
}

}  // namespace lp
