// accel_vfs.cpp — access/stat/lstat 热路径缓存（64 分片，短 TTL）。
#include "accel_vfs.h"

#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

#include "proc_guard.h"

namespace lp {
namespace {

constexpr int kShards = 64;
constexpr size_t kMaxPerShard = 4096;

struct Entry {
    long long expires = 0;
    int       result = 0;
    int       err = 0;
    bool      has_stat = false;
    struct stat st{};
};

struct Shard {
    std::mutex mutex;
    std::unordered_map<std::string, Entry> map;
};

Shard g_shards[kShards];
std::atomic<bool> g_enabled{false};
std::atomic<long long> g_ttl_ns{1000000000LL};
std::atomic<unsigned long long> g_hits{0};
std::atomic<unsigned long long> g_misses{0};

using AccessFn = int (*)(const char*, int);
using StatFn = int (*)(const char*, struct stat*);

AccessFn g_real_access = nullptr;
StatFn g_real_stat = nullptr;
StatFn g_real_lstat = nullptr;

inline AccessFn RealAccess() {
    if (!g_real_access) g_real_access = reinterpret_cast<AccessFn>(dlsym(RTLD_NEXT, "access"));
    return g_real_access;
}
inline StatFn RealStat() {
    if (!g_real_stat) g_real_stat = reinterpret_cast<StatFn>(dlsym(RTLD_NEXT, "stat"));
    return g_real_stat;
}
inline StatFn RealLstat() {
    if (!g_real_lstat) g_real_lstat = reinterpret_cast<StatFn>(dlsym(RTLD_NEXT, "lstat"));
    return g_real_lstat;
}

bool SkipPath(const char* p) {
    if (!p) return true;
    if (p[0] != '/') return false;
    if (std::strstr(p, "/proc/") || std::strstr(p, "/sys/") || std::strstr(p, "/dev/"))
        return true;
    if (std::strstr(p, "/save games/") || std::strstr(p, "/saves/")) return true;
    return false;
}

inline bool Lookup(const std::string& key, Entry& out) {
    const size_t idx = std::hash<std::string>{}(key) % kShards;
    Shard& s = g_shards[idx];
    std::lock_guard<std::mutex> lk(s.mutex);
    auto it = s.map.find(key);
    if (it == s.map.end()) return false;
    if (it->second.expires <= static_cast<long long>(NowNs())) {
        s.map.erase(it);
        return false;
    }
    out = it->second;
    return true;
}

inline void Store(const std::string& key, const Entry& e) {
    const size_t idx = std::hash<std::string>{}(key) % kShards;
    Shard& s = g_shards[idx];
    std::lock_guard<std::mutex> lk(s.mutex);
    if (s.map.size() >= kMaxPerShard) s.map.clear();
    s.map[key] = e;
}

}  // namespace

void InitVfsCache(bool enable, int ttl_ms) {
    if (ttl_ms <= 0) ttl_ms = 1000;
    g_ttl_ns.store(static_cast<long long>(ttl_ms) * 1000000LL);
    if (enable) {
        void* a = dlsym(RTLD_NEXT, "access");
        void* st = dlsym(RTLD_NEXT, "stat");
        void* lst = dlsym(RTLD_NEXT, "lstat");
        if (a) g_real_access = reinterpret_cast<AccessFn>(a);
        if (st) g_real_stat = reinterpret_cast<StatFn>(st);
        if (lst) g_real_lstat = reinterpret_cast<StatFn>(lst);
    }
    g_enabled.store(enable, std::memory_order_release);
    LogLine("[vfs] cache %s ttl_ms=%d", enable ? "on" : "off", ttl_ms);
}

VfsCacheSummary VfsCacheSnapshot() {
    VfsCacheSummary s;
    s.hits = g_hits.load();
    s.misses = g_misses.load();
    s.ttl_ms = static_cast<int>(g_ttl_ns.load() / 1000000LL);
    s.enabled = g_enabled.load();
    return s;
}

void VfsCacheClear() {
    for (auto& s : g_shards) {
        std::lock_guard<std::mutex> lk(s.mutex);
        s.map.clear();
    }
}

}  // namespace lp

// ---------------- 符号抢占 ----------------
extern "C" int access(const char* path, int mode) {
    if (!lp::g_enabled.load(std::memory_order_relaxed) || lp::SkipPath(path)) {
        return lp::RealAccess()(path, mode);
    }
    std::string key;
    key.reserve(std::strlen(path) + 8);
    key += 'A';
    key += path;
    key += static_cast<char>('0' + (mode & 7));
    lp::Entry e;
    if (lp::Lookup(key, e)) {
        lp::g_hits.fetch_add(1, std::memory_order_relaxed);
        errno = e.err;
        return e.result;
    }
    lp::g_misses.fetch_add(1, std::memory_order_relaxed);
    const int rc = lp::RealAccess()(path, mode);
    const int saved = errno;
    lp::Entry ne;
    ne.expires = static_cast<long long>(lp::NowNs()) + lp::g_ttl_ns.load();
    ne.result = rc;
    ne.err = saved;
    lp::Store(key, ne);
    errno = saved;
    return rc;
}

namespace {
template <typename Fn>
int StatCached(const char* path, struct stat* st, Fn real_fn, const char* tag) {
    if (!lp::g_enabled.load(std::memory_order_relaxed) || lp::SkipPath(path) || !st) {
        return real_fn(path, st);
    }
    std::string key;
    key.reserve(std::strlen(path) + 8);
    key += tag;
    key += path;
    lp::Entry e;
    if (lp::Lookup(key, e)) {
        lp::g_hits.fetch_add(1, std::memory_order_relaxed);
        if (e.result == 0 && e.has_stat) *st = e.st;
        errno = e.err;
        return e.result;
    }
    lp::g_misses.fetch_add(1, std::memory_order_relaxed);
    const int rc = real_fn(path, st);
    const int saved = errno;
    lp::Entry ne;
    ne.expires = static_cast<long long>(lp::NowNs()) + lp::g_ttl_ns.load();
    ne.result = rc;
    ne.err = saved;
    if (rc == 0) {
        ne.has_stat = true;
        ne.st = *st;
    }
    lp::Store(key, ne);
    errno = saved;
    return rc;
}
}  // namespace

extern "C" int stat(const char* path, struct stat* st) {
    lp::StatFn fn = lp::RealStat();
    return StatCached(path, st, fn, "S");
}
extern "C" int lstat(const char* path, struct stat* st) {
    lp::StatFn fn = lp::RealLstat();
    return StatCached(path, st, fn, "L");
}
