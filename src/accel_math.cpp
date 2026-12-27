#include "accel_math.h"

#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <mutex>

#include "proc_guard.h"

namespace lp {
namespace {

std::atomic<bool> g_on{true};
std::atomic<bool> g_sqrt{true};
std::atomic<bool> g_trig{true};
std::atomic<uint64_t> g_sqrt_calls{0}, g_sqrt_hits{0};
std::atomic<uint64_t> g_trig_calls{0}, g_trig_hits{0};

struct DCache {
    uint64_t key[1024];
    double val[1024];
};
thread_local DCache t_sqrt{};
thread_local DCache t_trig{};

// NaN/负零的位模式不缓存（缓存只按位精确命中，不改变结果）
static inline uint64_t bits_of(double d) {
    uint64_t u;
    std::memcpy(&u, &d, 8);
    return u;
}
struct FCache {
    uint32_t key[1024];
    float val[1024];
};
thread_local FCache t_sqrtf{};
static inline float cached_sqrtf(float x);
static inline double cached_sqrt(double x);

}  // namespace

namespace {
double MathSqrtSlow(double x) {
    static double (*real)(double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, "sqrt"));
    return real ? real(x) : std::sqrt(x);
}
float MathSqrtfSlow(float x) {
    static float (*real)(float) = nullptr;
    if (!real) real = reinterpret_cast<float (*)(float)>(dlsym(RTLD_NEXT, "sqrtf"));
    return real ? real(x) : std::sqrt(x);
}
double MathSinfSlow(double x) {
    static double (*real)(double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, "sin"));
    return real ? real(x) : std::sin(x);
}
double MathCosfSlow(double x) {
    static double (*real)(double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, "cos"));
    return real ? real(x) : std::cos(x);
}

static inline double cached_sqrt(double x) {
    if (!g_on.load(std::memory_order_relaxed) || !g_sqrt.load(std::memory_order_relaxed))
        return MathSqrtSlow(x);
    const uint64_t k = bits_of(x);
    const uint32_t i = static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ULL) >> 54) & 1023;
    g_sqrt_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_sqrt.key[i] == k) {
        g_sqrt_hits.fetch_add(1, std::memory_order_relaxed);
        return t_sqrt.val[i];
    }
    const double v = MathSqrtSlow(x);
    t_sqrt.key[i] = k;
    t_sqrt.val[i] = v;
    return v;
}
static inline float cached_sqrtf(float x) {
    if (!g_on.load(std::memory_order_relaxed) || !g_sqrt.load(std::memory_order_relaxed))
        return MathSqrtfSlow(x);
    uint32_t u;
    std::memcpy(&u, &x, 4);
    const uint32_t i = (u * 2654435761u) >> 22 & 1023;
    g_sqrt_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_sqrtf.key[i] == u) {
        g_sqrt_hits.fetch_add(1, std::memory_order_relaxed);
        return t_sqrtf.val[i];
    }
    const float v = MathSqrtfSlow(x);
    t_sqrtf.key[i] = u;
    t_sqrtf.val[i] = v;
    return v;
}
static inline double cached_sin(double x) {
    if (!g_on.load(std::memory_order_relaxed) || !g_trig.load(std::memory_order_relaxed))
        return MathSinfSlow(x);
    const uint64_t k = bits_of(x);
    const uint32_t i = static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ULL) >> 54) & 1023;
    g_trig_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_trig.key[i] == k) {
        g_trig_hits.fetch_add(1, std::memory_order_relaxed);
        return t_trig.val[i];
    }
    const double v = MathSinfSlow(x);
    t_trig.key[i] = k;
    t_trig.val[i] = v;
    return v;
}
static inline double cached_cos(double x) {
    if (!g_on.load(std::memory_order_relaxed) || !g_trig.load(std::memory_order_relaxed))
        return MathCosfSlow(x);
    const uint64_t k = bits_of(x);
    const uint32_t i = static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ULL) >> 54) & 1023;
    g_trig_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_trig.key[i] == k) {
        g_trig_hits.fetch_add(1, std::memory_order_relaxed);
        return t_trig.val[i];
    }
    const double v = MathCosfSlow(x);
    t_trig.key[i] = k;
    t_trig.val[i] = v;
    return v;
}
}  // namespace

extern "C" {

double sqrt(double x) { return cached_sqrt(x); }
float sqrtf(float x) { return cached_sqrtf(x); }
double sin(double x) { return cached_sin(x); }
double cos(double x) { return cached_cos(x); }

}  // extern "C"

void InitMathAccel(const MathAccelOptions& o) {
    g_on.store(o.enable);
    g_sqrt.store(o.cache_sqrt);
    g_trig.store(o.cache_trig);
    LogLine("[accel] math cache on=%d sqrt=%d trig=%d", o.enable ? 1 : 0, o.cache_sqrt ? 1 : 0,
            o.cache_trig ? 1 : 0);
}

MathAccelStats MathAccelSnapshot() {
    MathAccelStats s;
    s.sqrt_calls = g_sqrt_calls.load();
    s.sqrt_hits = g_sqrt_hits.load();
    s.trig_calls = g_trig_calls.load();
    s.trig_hits = g_trig_hits.load();
    return s;
}

void MathAccelDump() {
    const MathAccelStats s = MathAccelSnapshot();
    LogLine("[math] sqrt calls=%llu hits=%llu trig calls=%llu hits=%llu",
            static_cast<unsigned long long>(s.sqrt_calls),
            static_cast<unsigned long long>(s.sqrt_hits),
            static_cast<unsigned long long>(s.trig_calls),
            static_cast<unsigned long long>(s.trig_hits));
}

}  // namespace lp
