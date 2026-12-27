// test_accel.cpp — Linux 加速层自测：VFS 缓存命中、页缓存预热、分配器调参、拓扑识别、
// zlib-ng 桥接（crc32/adler32 数值一致 + deflate/inflate 往返）。
#include <dlfcn.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <zlib.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "accel_asyncsave.h"
#include "accel_probe.h"
#include "accel_malloc.h"
#include "accel_prefetch.h"
#include "accel_render.h"
#include "accel_sampler.h"
#include "accel_threadpool.h"
#include "accel_topo.h"
#include "accel_vfs.h"
#include "accel_algo.h"
#include "accel_zlib.h"
#include "accel_sim.h"
#include "accel_jit.h"
#include "accel_sched.h"
#include "accel_asset.h"
#include "accel_math.h"
#include <cmath>

static __attribute__((noinline)) int probe_target_fn(int x) { return x * 2 + 1; }

static __attribute__((noinline)) uint64_t sampler_burn_fn() {
    volatile uint64_t x = 1;
    for (int i = 0; i < 4000000; ++i) x = x * 6364136223846793005ULL + static_cast<uint64_t>(i);
    return x;
}

static int g_fail = 0;
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                  \
        }                                                              \
    } while (0)

int main() {
    // 1) VFS 缓存
    lp::InitVfsCache(true, 500);
    struct stat st;
    const int a1 = ::stat("/etc/passwd", &st);
    const int a2 = ::stat("/etc/passwd", &st);
    CHECK(a1 == 0 && a2 == 0);
    const lp::VfsCacheSummary vs = lp::VfsCacheSnapshot();
    std::printf("[test] vfs hits=%llu misses=%llu ttl=%d\n", vs.hits, vs.misses, vs.ttl_ms);
    CHECK(vs.hits >= 1);
    // /proc 直通：不缓存
    const int p1 = ::stat("/proc/self/stat", &st);
    CHECK(p1 == 0);
    {
        const lp::VfsCacheSummary vs2 = lp::VfsCacheSnapshot();
        CHECK(vs2.hits == vs.hits);
    }

    // 2) 页缓存预热
    char tmpl[] = "/tmp/hoi4pa_prefetch_XXXXXX";
    const char* dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    if (dir) {
        std::string f = std::string(dir) + "/a.txt";
        FILE* fp = std::fopen(f.c_str(), "w");
        if (fp) {
            std::fputs("hello prefetch\n", fp);
            std::fclose(fp);
        }
        const lp::PrefetchSummary ps = lp::PrefetchTree(dir, 100, 1 << 20, false);
        std::printf("[test] prefetch files=%d bytes=%llu\n", ps.files,
                    static_cast<unsigned long long>(ps.bytes));
        CHECK(ps.files == 1);
        std::remove(f.c_str());
        ::rmdir(dir);
    }

    // 3) 分配器调参
    lp::AllocTuneOptions mo;
    CHECK(lp::ApplyAllocTune(mo));

    // 3b) 存档异步 fsync
    {
        lp::AsyncSaveOptions ao;
        ao.enable = true;
        lp::InitAsyncSave(ao);
        char dt[] = "/tmp/hoi4pa_save games_XXXXXX";
        const char* sd = mkdtemp(dt);
        CHECK(sd != nullptr);
        if (sd) {
            const std::string sp = std::string(sd) + "/auto.hoi4";
            const int fd = ::open(sp.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
            CHECK(fd >= 0);
            if (fd >= 0) {
                const char* msg = "save payload";
                (void)!::write(fd, msg, std::strlen(msg));
                CHECK(::fsync(fd) == 0);
                ::close(fd);
            }
            lp::AsyncSaveDrain();
            const lp::AsyncSaveSummary as = lp::AsyncSaveSnapshot();
            std::printf("[test] asyncsave queued=%llu completed=%llu failed=%llu\n", as.queued,
                        as.completed, as.failed);
            CHECK(as.queued >= 1);
            CHECK(as.completed >= 1);
            std::remove(sp.c_str());
            ::rmdir(sd);
        }
    }

    // 4) 拓扑识别
    const lp::TopologySummary ts = lp::InitTopology(false, false);
    std::printf("[test] topo cpus=%d phys=%d smt=%d hybrid=%d selected=%d\n", ts.cpus,
                ts.physical_cores, ts.smt ? 1 : 0, ts.hybrid ? 1 : 0, ts.selected);
    CHECK(ts.cpus > 0);

    // 5) zlib-ng 桥
    lp::ZlibBridgeOptions zo;
    zo.hash = true;
    zo.stream = true;
    const int hooked = lp::InitZlibBridge(zo);
    std::printf("[test] zlib hooked=%d libzng=%d\n", hooked, lp::ZlibNgLoaded() ? 1 : 0);
    if (lp::ZlibNgLoaded()) {
        unsigned char data[4096];
        for (size_t i = 0; i < sizeof data; ++i)
            data[i] = static_cast<unsigned char>((i * 131 + (i >> 3)) & 0xFF);
        const uLong c = crc32(crc32(0L, Z_NULL, 0), data, sizeof data);
        const uLong ad = adler32(adler32(0L, Z_NULL, 0), data, sizeof data);
        std::printf("[test] crc32=%lx adler32=%lx\n", (unsigned long)c, (unsigned long)ad);
        // 与 zlib-ng 自身结果比对
        void* h = dlopen("libz-ng.so.2", RTLD_NOW | RTLD_LOCAL);
        if (h) {
            typedef uint32_t (*crc_fn)(uint32_t, const uint8_t*, uint32_t);
            typedef uint32_t (*adl_fn)(uint32_t, const uint8_t*, uint32_t);
            auto zc = reinterpret_cast<crc_fn>(dlsym(h, "zng_crc32"));
            auto za = reinterpret_cast<adl_fn>(dlsym(h, "zng_adler32"));
            if (zc) CHECK(static_cast<uint32_t>(c) == zc(0, data, sizeof data));
            if (za) CHECK(static_cast<uint32_t>(ad) == za(1, data, sizeof data));
        }

        // deflate/inflate 往返（经由 shim，z_stream 112B → zng_stream 104B 适配）
        unsigned char comp[8192];
        unsigned char back[4096];
        z_stream zs;
        std::memset(&zs, 0, sizeof zs);
        int rc = deflateInit(&zs, Z_DEFAULT_COMPRESSION);
        CHECK(rc == Z_OK);
        if (rc == Z_OK) {
            zs.next_in = data;
            zs.avail_in = static_cast<uInt>(sizeof data);
            zs.next_out = comp;
            zs.avail_out = static_cast<uInt>(sizeof comp);
            rc = deflate(&zs, Z_FINISH);
            CHECK(rc == Z_STREAM_END);
            const size_t comp_len = sizeof comp - zs.avail_out;
            std::printf("[test] deflate in=%zu out=%zu\n", sizeof data, comp_len);

            z_stream zi;
            std::memset(&zi, 0, sizeof zi);
            int ri = inflateInit(&zi);
            CHECK(ri == Z_OK);
            if (ri == Z_OK) {
                zi.next_in = comp;
                zi.avail_in = static_cast<uInt>(comp_len);
                zi.next_out = back;
                zi.avail_out = static_cast<uInt>(sizeof back);
                ri = inflate(&zi, Z_FINISH);
                CHECK(ri == Z_STREAM_END);
                CHECK(zi.total_out == sizeof data);
                CHECK(std::memcmp(back, data, sizeof data) == 0);
                CHECK(inflateEnd(&zi) == Z_OK);
            }
            CHECK(deflateEnd(&zs) == Z_OK);
        }
        if (h) dlclose(h);
    }

    // 5b) zlib 桥命中计数：往返测试应已累计到非零
    {
        const uint64_t zh = lp::ZlibBridgeTotalHits();
        std::printf("[test] zlibhits total=%llu\n", static_cast<unsigned long long>(zh));
        CHECK(zh > 0);
        lp::ZlibBridgeDumpHits();
    }

    // 6) 探针：透传计数桩（不改变被钩函数行为）
    {
        lp::Hook pk;
        const char* perr = nullptr;
        const bool ok = lp::ProbeInstallFunction("test.probe_target", (void*)&probe_target_fn,
                                                 pk, &perr);
        std::printf("[test] probe install=%d%s%s\n", ok ? 1 : 0, ok ? "" : " err=",
                    ok ? "" : (perr ? perr : "?"));
        CHECK(ok);
        if (ok) {
            const int r = probe_target_fn(1) + probe_target_fn(2) + probe_target_fn(3);
            CHECK(r == 15);
            CHECK(lp::ProbeCount("test.probe_target") == 3);
            lp::ProbeDump();
            lp::RemoveHook(pk);
        }
    }

    // 7) SIGPROF 采样剖析器：采到 RIP，并归到锚点函数区间
    {
        const bool started = lp::SamplerStart(1000);
        CHECK(started);
        if (started) {
            for (int i = 0; i < 3; ++i) (void)sampler_burn_fn();
            lp::SamplerStop();
            const uint64_t total = lp::SamplerTotal();
            std::printf("[test] sampler total=%llu\n", static_cast<unsigned long long>(total));
            CHECK(total > 0);
            std::vector<lp::AnchorResult> as(1);
            as[0].name = "test.burn";
            as[0].func = reinterpret_cast<uintptr_t>(&sampler_burn_fn);
            as[0].refs = 1;
            const std::vector<std::string> top = lp::SamplerTop(as, 5);
            for (const std::string& l : top) std::printf("%s\n", l.c_str());
            CHECK(!top.empty());
        }
    }

    // 8) 可执行页单字节补丁 + 线程池上限余量
    {
        void* pg = ::mmap(nullptr, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        CHECK(pg != MAP_FAILED);
        if (pg != MAP_FAILED) {
            uint8_t* b = static_cast<uint8_t*>(pg);
            b[0] = 0x40;
            const char* perr = nullptr;
            const bool ok = lp::PatchExecByte(b, 0x40, 0x7f, &perr);
            std::printf("[test] patch exec ok=%d byte=0x%02X%s%s\n", ok ? 1 : 0, b[0],
                        ok ? "" : " err=", ok ? "" : (perr ? perr : "?"));
            CHECK(ok && b[0] == 0x7f);
            const bool bad = lp::PatchExecByte(b, 0x40, 0x20, &perr);
            CHECK(!bad && b[0] == 0x7f);
            ::munmap(pg, 4096);
        }
        CHECK(lp::ThreadPoolLimitHits() == 0);
    }

    // 9) 纯算法内核（#1 4 叉堆 / #2 FixedSqrt 缓存 / #8 RH24 / SSE2 扫描）
    {
        lp::FixedSqrtCacheReset();
        int bad = 0;
        for (uint32_t v : {0u, 1u, 2u, 3u, 16u, 256u, 65535u, 65536u, 1000000u, 0x7FFFFFFFu}) {
            const uint32_t a = lp::FixedSqrtRef(v);
            const uint32_t b = lp::FixedSqrtCached(v);
            const uint32_t c = lp::FixedSqrtCached(v);
            if (a != b || b != c) ++bad;
        }
        std::printf("[test] fixedsqrt bad=%d ref(65536)=%u\n", bad, lp::FixedSqrtRef(65536u));
        CHECK(bad == 0);
        for (uint32_t v = 1; v < 2000; ++v) {
            if (lp::FixedSqrtRef(v) != lp::FixedSqrtCached(v)) { ++bad; break; }
        }
        CHECK(bad == 0);

        lp::FourAryIndexedHeap h;
        for (uint32_t i = 0; i < 500; ++i) h.Push((static_cast<uint64_t>(i) * 7919u) % 1000u, i);
        CHECK(h.Size() == 500);
        bool sorted = true;
        uint64_t prev = 0, k = 0;
        uint32_t v = 0;
        while (h.Pop(&k, &v)) { if (k < prev) { sorted = false; break; } prev = k; }
        std::printf("[test] fourary sorted=%d size=%zu\n", sorted ? 1 : 0, h.Size());
        CHECK(sorted && h.Size() == 0);

        lp::FourAryIndexedHeap h2;
        h2.Push(100, 7);
        CHECK(h2.DecreaseKey(7, 5) && !h2.DecreaseKey(7, 9));
        uint64_t k2 = 0; uint32_t v2 = 0;
        CHECK(h2.Pop(&k2, &v2) && k2 == 5 && v2 == 7);

        lp::RobinHoodMap24 rh(1024);
        uint64_t keys[4][3] = {{1,2,3},{4,5,6},{7,8,9},{1,2,4}};
        for (int i = 0; i < 4; ++i) rh.Insert(keys[i], static_cast<uint32_t>(i + 1));
        uint32_t got = 0;
        bool all = true;
        for (int i = 0; i < 4; ++i) { if (!rh.Find(keys[i], &got) || got != static_cast<uint32_t>(i + 1)) all = false; }
        uint64_t miss[3] = {9,9,9};
        std::printf("[test] rh24 size=%zu probe_max=%u all=%d miss=%d\n", rh.Size(), rh.ProbeMax(), all ? 1 : 0, !rh.Find(miss, &got));
        CHECK(all && rh.Size() == 4 && !rh.Find(miss, &got));

        uint32_t arr[9] = {0,0,0,0,0,0,0,0,0};
        CHECK(!lp::Sse2AnyNonZero(arr, 9) && lp::Sse2OrReduce(arr, 9) == 0);
        arr[7] = 0x40;
        CHECK(lp::Sse2AnyNonZero(arr, 9) && lp::Sse2OrReduce(arr, 9) == 0x40);
    }

    // 10) #1–#8 / #9–#17 剩余内核（Linux 原生实现）
    {
        // ---- #1 P-WCH 见证缓存 / scatter diff / 缓冲池 ----
        lp::SupplyWitnessCache wc(1u << 10);
        uint64_t gh[2] = {11, 22};
        wc.SetGraphHash(gh);
        wc.BeginGeneration(1);
        wc.Put(3, 100, 77, 4321);
        uint32_t pred = 0;
        uint64_t dist = 0;
        const bool hit = wc.Lookup(3, 100, &pred, &dist);
        CHECK(hit && pred == 77 && dist == 4321);
        wc.BeginGeneration(2);
        CHECK(!wc.Lookup(3, 100, &pred, &dist));
        wc.BeginGeneration(1);
        wc.Put(3, 100, 77, 4321);
        uint64_t gh2[2] = {11, 23};
        wc.SetGraphHash(gh2);
        CHECK(!wc.Lookup(3, 100, &pred, &dist));
        std::printf("[test] sim witness hits=%llu misses=%llu\n",
                    static_cast<unsigned long long>(wc.hits()),
                    static_cast<unsigned long long>(wc.misses()));

        const uint8_t oldv[6] = {1, 2, 3, 4, 5, 6};
        const uint8_t newv[6] = {1, 2, 9, 4, 7, 6};
        const lp::ScatterDiff sd = lp::DiffScatter(oldv, newv, 6);
        CHECK(sd.first == 2 && sd.last == 5 && sd.changed == 2);
        uint8_t dst[6] = {1, 2, 3, 4, 5, 6};
        CHECK(lp::ApplyScatterDiff(newv, dst, sd, 6) == 2);
        CHECK(dst[2] == 9 && dst[4] == 7 && dst[3] == 4);

        float* b1 = lp::SupplyBufAcquire(128);
        CHECK(b1 != nullptr);
        b1[0] = 3.5f;
        lp::SupplyBufRelease(b1);
        float* b2 = lp::SupplyBufAcquire(128);
        CHECK(b2 == b1 && b2[0] == 3.5f);
        lp::SupplyBufRelease(b2);

        // ---- #2 摩托化单趟 / 闭式 / 记分缓存 ----
        const uint8_t motor[8] = {1, 0, 1, 0, 1, 1, 0, 0};
        const float wts[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        CHECK(lp::MotorizationFactorSingle(motor, wts, 8) == lp::MotorizationFactorRef(motor, wts, 8));
        CHECK(lp::SupplyScoreClosedForm(100.0) == lp::SupplyScoreIterative(100.0));
        lp::SupplyScoreMemo memo;
        uint32_t sc = 0;
        CHECK(!memo.Lookup(5, 1, &sc));
        memo.Store(5, 1, 99);
        CHECK(memo.Lookup(5, 1, &sc) && sc == 99 && !memo.Lookup(5, 2, &sc));

        // ---- #3 和会批处理 / 外交去重 ----
        lp::BundleCoalescer bc;
        bc.Begin();
        bc.Add(10); bc.Add(10); bc.Add(20);
        CHECK(bc.InBundle() && bc.Pending() == 2 && bc.Merged() == 1);
        const std::vector<uint32_t> took = bc.Take();
        CHECK(took.size() == 2 && took[0] == 10 && took[1] == 20);
        bc.Add(30);
        bc.End();
        CHECK(!bc.InBundle() && bc.Flushes() == 1 && bc.Pending() == 0);
        lp::DiploTargetSet ds;
        ds.Add(7); ds.Add(7); ds.Add(9);
        CHECK(ds.Size() == 2 && ds.Contains(9) && !ds.Contains(8));

        // ---- #4 空军折叠 / 命令组 / 属性 SSE2 / 装备索引 / 单位扫清 ----
        const uint32_t air[5] = {10, 20, 30, 40, 50};
        CHECK(lp::AirPowerFold(air, 5) == 150);
        lp::OrderGroupIndex ogi;
        ogi.SetOwner(100, 2);
        uint32_t owner = 0;
        CHECK(ogi.FindOwner(100, &owner) && owner == 2 && !ogi.FindOwner(101, &owner));
        const uint32_t stats[8] = {1, 0, 0, 0, 0, 0, 0, 0};
        CHECK(lp::UnitStatAccumSse2(stats, 8) == 1);
        lp::EquipmentStockpileIndex esi;
        esi.Add(5, 10); esi.Add(5, -3); esi.Add(6, 1);
        CHECK(esi.Get(5) == 7 && esi.Get(6) == 1);
        esi.Sweep(1);
        CHECK(esi.Size() == 1);
        uint8_t alive[6] = {1, 0, 1, 0, 1, 0};
        CHECK(lp::UnitSweep(alive, 6) == 3 && alive[2] == 1);

        // ---- #5 科研共享 / 贸易同步 / 宗主链 ----
        lp::TechShareCache tsc;
        CHECK(tsc.Get(1, 2) == 0xFFFFFFFFu);
        tsc.Set(1, 2, 5);
        CHECK(tsc.Get(1, 2) == 5);
        const lp::TradeSyncResult tsr = lp::TradeSyncDiff({1, 2, 3}, {3, 4});
        CHECK(tsr.added.size() == 1 && tsr.added[0] == 4 && tsr.removed.size() == 2);
        const uint32_t parent[4] = {1, 2, 2, 9};
        CHECK(lp::FindOverlordChain(parent, 4, 0) == 2);
        CHECK(lp::FindOverlordChain(parent, 4, 3) == 3);

        // ---- #6 串行更新 / AI 模板 / UI 树 / 库存饱和 ----
        lp::SerialUpdateQueue suq;
        suq.Push(4); suq.Push(4); suq.Push(2);
        std::vector<uint32_t> drained;
        CHECK(suq.Drain(&drained) == 2 && drained[0] == 4 && drained[1] == 2);
        lp::AiTemplateCache ait;
        uint32_t tv = 0;
        CHECK(!ait.Lookup(9, &tv));
        ait.Store(9, 3);
        CHECK(ait.Lookup(9, &tv) && tv == 3);
        const std::vector<uint32_t> fc = {1, 0xFFFFFFFFu, 0xFFFFFFFFu};
        const std::vector<uint32_t> ns = {0xFFFFFFFFu, 2, 0xFFFFFFFFu};
        const std::vector<uint32_t> pre = lp::UiTreePreorder(fc, ns, 0);
        CHECK(pre.size() == 3 && pre[0] == 0 && pre[1] == 1 && pre[2] == 2);
        CHECK(lp::StockpileSaturatingAdd(5, 5, 8) == 8);
        CHECK(lp::StockpileSaturatingAdd(-5, -5, 8) == -8);
        CHECK(lp::StockpileSaturatingAdd(1, 2, 8) == 3);

        // ---- #8 修正影子 / 哈希字符串 / FNV / SeqLock 表 ----
        static lp::ModifierShadow shadow;
        shadow.Write(123, -456);
        int32_t sv = 0;
        CHECK(shadow.Read(123, &sv) && sv == -456);
        lp::HashedStrIndex hsi(64);
        hsi.Insert("alpha", 11);
        hsi.Insert("beta", 22);
        uint32_t hv = 0;
        CHECK(hsi.Size() == 2 && hsi.Find("beta", &hv) && hv == 22 && !hsi.Find("gamma", &hv));
        CHECK(lp::Fnv1aSw("hello", 5) == 0xa430d84680aabd0bULL);
        lp::SeqLockTokenTable tok;
        tok.Put(7, "abc");
        std::string tokout;
        CHECK(tok.Get(7, &tokout) && tokout == "abc" && !tok.Get(8, &tokout));

        // ---- #7 W^X x64 JIT / K-SWI / 精神扫描 / S-FOLD ----
        lp::TriggerJit jit;
        std::string jerr;
        const std::vector<lp::JitInstr> prog = {
            {lp::JitOp::PushImm, 7},
            {lp::JitOp::LoadArg, 0},
            {lp::JitOp::Add, 0},
            {lp::JitOp::Ret, 0},
        };
        const bool jok = jit.Build(prog, &jerr);
        CHECK(jok);
        if (jok) {
            const int64_t args[2] = {5, 0};
            CHECK(jit.Eval(args) == 12);
            std::printf("[test] jit ok=1 eval=%lld size=%zu\n",
                        static_cast<long long>(jit.Eval(args)), jit.CodeSize());
        } else {
            std::printf("[test] jit build failed: %s\n", jerr.c_str());
        }
        lp::TriggerJit jit2;
        const std::vector<lp::JitInstr> prog2 = {
            {lp::JitOp::PushImm, 1},
            {lp::JitOp::LoadArg, 0},
            {lp::JitOp::CmpLt, 0},
            {lp::JitOp::Ret, 0},
        };
        if (jit2.Build(prog2, &jerr)) {
            const int64_t args[2] = {5, 0};
            CHECK(jit2.Eval(args) == 1);
            const int64_t args2[2] = {0, 0};
            CHECK(jit2.Eval(args2) == 0);
        } else {
            CHECK(false);
        }
        lp::FlagIndex fi;
        fi.Set(42);
        CHECK(fi.Has(42) && !fi.Has(43));
        fi.Clear();
        CHECK(!fi.Has(42));
        const uint32_t spir[6] = {0, 0, 0, 0, 7, 0};
        CHECK(lp::SpiritScanSse2(spir, 6) == 4);
        const uint32_t keys[4] = {1, 2, 1, 3};
        const uint32_t vals[4] = {5, 6, 7, 8};
        CHECK(lp::FoldTradeUpdate(keys, vals, 4, 1) == 12);

        // ---- #9 WAITPKG / 工作窃取 / LPT；#16 函数索引 / CSR / 稀缺锚点 ----
        std::printf("[test] waitpkg=%d\n", lp::CpuHasWaitpkg() ? 1 : 0);
        lp::WaitBarrier(500);
        lp::WorkStealDeque wsd(16);
        wsd.Push(1); wsd.Push(2);
        uint64_t dv = 0;
        CHECK(wsd.Pop(&dv) && dv == 2);
        CHECK(wsd.Steal(&dv) && dv == 1);
        CHECK(!wsd.Pop(&dv) && wsd.Size() == 0);
        const lp::LptAssign lpt = lp::LptSchedule({5, 3, 2}, 2);
        CHECK(lpt.worker.size() == 3 && lpt.makespan == 5);
        lp::FuncIndex fni({{0x100, 0x200}, {0x300, 0x400}});
        CHECK(fni.Find(0x150) != nullptr && fni.Find(0x250) == nullptr);
        const lp::CallGraphCsr cg = lp::BuildCallGraph(3, {{0, 1}, {0, 2}, {2, 0}});
        CHECK(cg.OutDegree(0) == 2 && cg.OutDegree(1) == 0 && cg.OutDegree(2) == 1);
        const uint8_t anchor_data[6] = {0xAA, 0xBB, 0xAA, 0xBB, 0x11, 0x22};
        const lp::RareAnchor ra = lp::FindRarestPrefix(anchor_data, 6);
        CHECK(ra.found && ra.count == 1 && ra.prefix == 0x2211u);

        // ---- #10/#11/#12/#13/#14/#17 资产哈希帧治理 ----
        char sdir[] = "/tmp/hoi4pa_shader_XXXXXX";
        CHECK(::mkdtemp(sdir) != nullptr);
        lp::ShaderCache cache(sdir);
        CHECK(!cache.Load("src", nullptr));
        CHECK(cache.Store("src", "compiled-blob"));
        std::string sblob;
        CHECK(cache.Load("src", &sblob) && sblob == "compiled-blob");
        lp::TextureNegCache tnc;
        CHECK(!tnc.IsMissing("/gfx/missing.dds"));
        tnc.MarkMissing("/gfx/missing.dds");
        CHECK(tnc.IsMissing("/gfx/missing.dds") && tnc.Size() == 1);
        CHECK(lp::AdaptiveBufferSize(100) == (64u << 10));
        CHECK(lp::AdaptiveBufferSize(1u << 20) == (1u << 20));
        CHECK(lp::AdaptiveBufferSize(8u << 20) == (4u << 20));

        uint64_t h1[4] = {}, h2[4] = {};
        lp::MurmurHash3Stream4("hello world", 11, h1);
        lp::MurmurHash3Stream4("hello world", 11, h2);
        CHECK(std::memcmp(h1, h2, sizeof h1) == 0);
        const std::string md5_empty = lp::Md5Hex("", 0);
        const std::string md5_abc = lp::Md5Hex("abc", 3);
        std::printf("[test] md5 empty=%s abc=%s\n", md5_empty.c_str(), md5_abc.c_str());
        CHECK(md5_empty == "d41d8cd98f00b204e9800998ecf8427e");
        CHECK(md5_abc == "900150983cd24fb0d6963f7d28e17f72");

        std::string spath = std::string(sdir) + "/save.hoi4";
        CHECK(lp::SaveSpoolWriteAtomic(spath, "save-data", 9));
        FILE* sf = std::fopen(spath.c_str(), "rb");
        CHECK(sf != nullptr);
        if (sf) {
            char sbuf[16] = {};
            CHECK(std::fread(sbuf, 1, 9, sf) == 9 && std::memcmp(sbuf, "save-data", 9) == 0);
            std::fclose(sf);
        }
        lp::FrameGovernor fg(16.0);
        CHECK(fg.OnFrame(1000000) == 0);
        const uint64_t fns1 = fg.OnFrame(1000000 + 32ull * 1000000ull);
        CHECK(fns1 > 0);
        lp::GuiThrottle gt(100000000ull);
        CHECK(gt.ShouldUpdate(123, 1000));
        CHECK(!gt.ShouldUpdate(123, 2000));
        CHECK(gt.ShouldUpdate(123, 1000 + 100000000ull));
        std::vector<uint16_t> rk = {5, 1, 3};
        lp::SortRenderKeys16(rk);
        CHECK(rk[0] == 1 && rk[1] == 3 && rk[2] == 5);
        lp::MpWindow mw;
        CHECK(mw.Window() == 8);
        mw.OnAck();
        CHECK(mw.Window() == 9);
        mw.OnLoss();
        CHECK(mw.Window() == 8);
        mw.OnTimeout();
        CHECK(mw.Window() == 8);
        int reset_calls = 0;
        lp::SessionBus bus;
        bus.Register([&reset_calls] { ++reset_calls; });
        bus.Register([&reset_calls] { ++reset_calls; });
        bus.ResetAll();
        CHECK(reset_calls == 2);

        // #2 sqrt 缓存接线（LD_PRELOAD 符号抢占）：-O2 会把 std::sqrt 编成 sqrtsd，故经 dlsym 取符号做间接调用
        {
            const lp::MathAccelStats b = lp::MathAccelSnapshot();
            using SqrtFn = double (*)(double);
            SqrtFn ps = reinterpret_cast<SqrtFn>(dlsym(RTLD_DEFAULT, "sqrt"));
            CHECK(ps != nullptr);
            volatile double d = 12345.678;
            double r1 = ps ? ps(d) : 0.0;
            double r2 = ps ? ps(d) : 0.0;
            CHECK(r1 == r2 && r1 > 111.0 && r1 < 112.0);
            lp::MathAccelDump();
            const lp::MathAccelStats a = lp::MathAccelSnapshot();
            CHECK(a.sqrt_calls >= b.sqrt_calls + 2);
            CHECK(a.sqrt_hits >= b.sqrt_hits + 1);
            lp::InitMathAccel(lp::MathAccelOptions{});
        }
        std::printf("[test] kernel layer ok\n");
    }

    std::printf(g_fail == 0 ? "[test] ALL PASS\n" : "[test] FAILURES=%d\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
