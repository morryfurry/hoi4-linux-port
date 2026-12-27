// accel_math.h — libm 热点函数缓存（#2 Sqrt 缓存 的 Linux 接线：LD_PRELOAD 抢占导入的 libm 符号）
#pragma once
#include <cstdint>

namespace lp {

struct MathAccelOptions {
    bool enable = true;
    bool cache_sqrt = true;   // sqrt / sqrtf
    bool cache_trig = true;   // sinf / cosf
    bool cache_exp = true;    // exp / expf
    bool cache_log = true;    // log / logf
};

struct MathAccelStats {
    uint64_t sqrt_calls = 0, sqrt_hits = 0;
    uint64_t trig_calls = 0, trig_hits = 0;
    uint64_t exp_calls = 0, exp_hits = 0;
    uint64_t log_calls = 0, log_hits = 0;
    uint64_t pow_calls = 0, pow_hits = 0;
};

// 装好导出符号的抢占（本模块在库被加载时即生效；此函数只做统计清零与开关）。
void InitMathAccel(const MathAccelOptions& opt);
MathAccelStats MathAccelSnapshot();
void MathAccelDump();

}  // namespace lp
