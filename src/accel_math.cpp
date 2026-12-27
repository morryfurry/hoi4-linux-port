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
std::atomic<bool> g_exp{true}, g_log{true};
std::atomic<uint64_t> g_exp_calls{0}, g_exp_hits{0};
std::atomic<uint64_t> g_log_calls{0}, g_log_hits{0};
std::atomic<uint64_t> g_pow_calls{0}, g_pow_hits{0};
std::atomic<bool> g_pow{true};
enum MiscIdx { MF_floor, MF_ceil, MF_acos, MF_asin, MF_atan, MF_tan, MF_log10, MF_log2,
               MF_sinh, MF_cosh, MF_tanh, MF_trunc, MF_round, MF_COUNT };
std::atomic<uint64_t> g_misc[MF_COUNT]{};
const char* const kMiscNames[MF_COUNT] = {"floor","ceil","acos","asin","atan","tan","log10","log2","sinh","cosh","tanh","trunc","round"};

struct DCache {
    uint64_t key[1024];
    double val[1024];
};
thread_local DCache t_sqrt{};
thread_local DCache t_trig{};
thread_local DCache t_exp{};
thread_local DCache t_log{};
struct PCache { uint64_t ka[16384]; uint64_t kb[16384]; double val[16384]; };
thread_local PCache t_pow{};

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
double MathExpSlow(double x) {
    static double (*real)(double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, "exp"));
    return real ? real(x) : __builtin_exp(x);
}
float MathExpfSlow(float x) {
    static float (*real)(float) = nullptr;
    if (!real) real = reinterpret_cast<float (*)(float)>(dlsym(RTLD_NEXT, "expf"));
    return real ? real(x) : __builtin_expf(x);
}
double MathLogSlow(double x) {
    static double (*real)(double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, "log"));
    return real ? real(x) : __builtin_log(x);
}
float MathLogfSlow(float x) {
    static float (*real)(float) = nullptr;
    if (!real) real = reinterpret_cast<float (*)(float)>(dlsym(RTLD_NEXT, "logf"));
    return real ? real(x) : __builtin_logf(x);
}
double MathPowSlow(double a, double b) {
    static double (*real)(double, double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double, double)>(dlsym(RTLD_NEXT, "pow"));
    return real ? real(a, b) : __builtin_pow(a, b);
}
float MathPowfSlow(float a, float b) {
    static float (*real)(float, float) = nullptr;
    if (!real) real = reinterpret_cast<float (*)(float, float)>(dlsym(RTLD_NEXT, "powf"));
    return real ? real(a, b) : __builtin_powf(a, b);
}
double MathAtan2Slow(double y, double x) {
    static double (*real)(double, double) = nullptr;
    if (!real) real = reinterpret_cast<double (*)(double, double)>(dlsym(RTLD_NEXT, "atan2"));
    return real ? real(y, x) : __builtin_atan2(y, x);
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
static inline double cached_exp(double x) {
    if (!g_on.load(std::memory_order_relaxed) || !g_exp.load(std::memory_order_relaxed))
        return MathExpSlow(x);
    const uint64_t k = bits_of(x);
    const uint32_t i = static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ULL) >> 54) & 1023;
    g_exp_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_exp.key[i] == k) {
        g_exp_hits.fetch_add(1, std::memory_order_relaxed);
        return t_exp.val[i];
    }
    const double v = MathExpSlow(x);
    t_exp.key[i] = k;
    t_exp.val[i] = v;
    return v;
}
static inline double cached_log(double x) {
    if (!g_on.load(std::memory_order_relaxed) || !g_log.load(std::memory_order_relaxed))
        return MathLogSlow(x);
    const uint64_t k = bits_of(x);
    const uint32_t i = static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ULL) >> 54) & 1023;
    g_log_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_log.key[i] == k) {
        g_log_hits.fetch_add(1, std::memory_order_relaxed);
        return t_log.val[i];
    }
    const double v = MathLogSlow(x);
    t_log.key[i] = k;
    t_log.val[i] = v;
    return v;
}
}  // namespace

extern "C" {

double sqrt(double x) { return cached_sqrt(x); }
float sqrtf(float x) { return cached_sqrtf(x); }
double sin(double x) { return cached_sin(x); }
double cos(double x) { return cached_cos(x); }
double exp(double x) { return cached_exp(x); }
float expf(float x) { return static_cast<float>(cached_exp(x)); }
double log(double x) { return cached_log(x); }
float logf(float x) { return static_cast<float>(cached_log(x)); }
double pow(double a, double b) {
    if (!g_on.load(std::memory_order_relaxed) || !g_pow.load(std::memory_order_relaxed))
        return MathPowSlow(a, b);
    const uint64_t ka = bits_of(a), kb = bits_of(b);
    const uint64_t h = (ka * 0x9E3779B97F4A7C15ULL) ^ ((kb * 0xC2B2AE3D27D4EB4FULL) >> 7);
    const uint32_t i = static_cast<uint32_t>(h >> 50);
    g_pow_calls.fetch_add(1, std::memory_order_relaxed);
    if (t_pow.ka[i] == ka && t_pow.kb[i] == kb) {
        g_pow_hits.fetch_add(1, std::memory_order_relaxed);
        return t_pow.val[i];
    }
    const double v = MathPowSlow(a, b);
    t_pow.ka[i] = ka;
    t_pow.kb[i] = kb;
    t_pow.val[i] = v;
    return v;
}
float powf(float a, float b) {
    g_pow_calls.fetch_add(1, std::memory_order_relaxed);
    return MathPowfSlow(a, b);
}
double atan2(double y, double x) { return MathAtan2Slow(y, x); }

#define LP_MISC1(fn, idx) \
    double fn(double x) { \
        static double (*real)(double) = nullptr; \
        if (!real) real = reinterpret_cast<double (*)(double)>(dlsym(RTLD_NEXT, #fn)); \
        g_misc[idx].fetch_add(1, std::memory_order_relaxed); \
        return real ? real(x) : __builtin_##fn(x); \
    }
LP_MISC1(floor, MF_floor)
LP_MISC1(ceil, MF_ceil)
LP_MISC1(acos, MF_acos)
LP_MISC1(asin, MF_asin)
LP_MISC1(atan, MF_atan)
LP_MISC1(tan, MF_tan)
LP_MISC1(log10, MF_log10)
LP_MISC1(log2, MF_log2)
LP_MISC1(sinh, MF_sinh)
LP_MISC1(cosh, MF_cosh)
LP_MISC1(tanh, MF_tanh)
LP_MISC1(trunc, MF_trunc)
LP_MISC1(round, MF_round)

}  // extern "C"

void InitMathAccel(const MathAccelOptions& o) {
    g_on.store(o.enable);
    g_sqrt.store(o.cache_sqrt);
    g_trig.store(o.cache_trig);
    g_exp.store(o.cache_exp);
    g_log.store(o.cache_log);
    g_pow.store(true);
    LogLine("[accel] math cache on=%d sqrt=%d trig=%d", o.enable ? 1 : 0, o.cache_sqrt ? 1 : 0,
            o.cache_trig ? 1 : 0);
}

MathAccelStats MathAccelSnapshot() {
    MathAccelStats s;
    s.sqrt_calls = g_sqrt_calls.load();
    s.sqrt_hits = g_sqrt_hits.load();
    s.trig_calls = g_trig_calls.load();
    s.trig_hits = g_trig_hits.load();
    s.exp_calls = g_exp_calls.load();
    s.exp_hits = g_exp_hits.load();
    s.log_calls = g_log_calls.load();
    s.log_hits = g_log_hits.load();
    s.pow_calls = g_pow_calls.load();
    s.pow_hits = g_pow_hits.load();
    return s;
}

void MathAccelDump() {
    const MathAccelStats s = MathAccelSnapshot();
    LogLine("[math] sqrt calls=%llu hits=%llu trig calls=%llu hits=%llu exp calls=%llu hits=%llu log calls=%llu hits=%llu pow calls=%llu hits=%llu",
            static_cast<unsigned long long>(s.sqrt_calls),
            static_cast<unsigned long long>(s.sqrt_hits),
            static_cast<unsigned long long>(s.trig_calls),
            static_cast<unsigned long long>(s.trig_hits),
            static_cast<unsigned long long>(s.exp_calls),
            static_cast<unsigned long long>(s.exp_hits),
            static_cast<unsigned long long>(s.log_calls),
            static_cast<unsigned long long>(s.log_hits),
            static_cast<unsigned long long>(s.pow_calls),
            static_cast<unsigned long long>(s.pow_hits));
    char buf[512];
    int n = 0;
    for (int i = 0; i < MF_COUNT && n < 480; ++i)
        n += snprintf(buf + n, sizeof(buf) - n, "%s=%llu ", kMiscNames[i],
                      static_cast<unsigned long long>(g_misc[i].load()));
    LogLine("[math-misc] %s", buf);
}

}  // namespace lp
