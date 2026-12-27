#include "accel_yield.h"

#include <dlfcn.h>
#include <sched.h>

#include <atomic>
#include <cstdio>
#include <time.h>

#include "proc_guard.h"

namespace lp {
namespace {

std::atomic<bool> g_enabled{false};
std::atomic<int> g_spin{64};
std::atomic<int> g_every{16};
std::atomic<uint64_t> g_calls{0}, g_spun{0}, g_yielded{0}, g_slept{0};
std::atomic<int> g_sleep_us{0};

int (*RealYield())(void) {
    static int (*f)(void) = nullptr;
    if (!f) f = reinterpret_cast<int (*)(void)>(dlsym(RTLD_NEXT, "sched_yield"));
    return f;
}

}  // namespace
}  // namespace lp

extern "C" int sched_yield(void) {
    using namespace lp;
    if (!g_enabled.load(std::memory_order_relaxed)) return RealYield()();
    g_calls.fetch_add(1, std::memory_order_relaxed);
    const int su = g_sleep_us.load(std::memory_order_relaxed);
    if (su > 0) {
        struct timespec ts;
        ts.tv_sec = su / 1000000;
        ts.tv_nsec = static_cast<long>(su % 1000000) * 1000L;
        nanosleep(&ts, nullptr);
        g_slept.fetch_add(1, std::memory_order_relaxed);
        return 0;
    }
    const int every = g_every.load(std::memory_order_relaxed);
    thread_local uint32_t t_n = 0;
    if (every <= 0 || (++t_n % static_cast<uint32_t>(every)) == 0) {
        g_yielded.fetch_add(1, std::memory_order_relaxed);
        return RealYield()();
    }
    const int n = g_spin.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) __builtin_ia32_pause();
    g_spun.fetch_add(1, std::memory_order_relaxed);
    return 0;
}

namespace lp {

void InitYieldAccel(const YieldAccelOptions& o) {
    g_spin.store(o.spin_pauses);
    g_every.store(o.yield_every);
    g_sleep_us.store(o.sleep_us);
    g_enabled.store(o.enable);
    LogLine("[yield] on=%d spin_pauses=%d yield_every=%d sleep_us=%d", o.enable ? 1 : 0,
            o.spin_pauses, o.yield_every, o.sleep_us);
}

YieldAccelStats YieldAccelSnapshot() {
    YieldAccelStats s;
    s.calls = g_calls.load();
    s.spun = g_spun.load();
    s.yielded = g_yielded.load();
    s.slept = g_slept.load();
    return s;
}

void YieldAccelDump() {
    const YieldAccelStats s = YieldAccelSnapshot();
    LogLine("[yield] calls=%llu spun=%llu yielded=%llu slept=%llu",
            static_cast<unsigned long long>(s.calls),
            static_cast<unsigned long long>(s.spun),
            static_cast<unsigned long long>(s.yielded),
            static_cast<unsigned long long>(s.slept));
}

}  // namespace lp
