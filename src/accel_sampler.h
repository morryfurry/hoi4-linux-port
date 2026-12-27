// accel_sampler.h — SIGPROF 采样剖析：把 RIP 采样按锚点函数入口归并，
// 用于在真实 hoi4 里判断 #1-#8 哪些函数是热点，给移植排序。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "anchor_scan.h"
#include "fn_bounds.h"

namespace lp {

// 启动 / 停止 ITIMER_PROF 采样（hz = 每秒采样次数，典型 100-1000）。
bool SamplerStart(int hz);
void SamplerStop();
uint64_t SamplerTotal();
// 主线程（引导线程）样本数与 main-only 的 top 函数（找主线程瓶颈用）。
uint64_t SamplerMainTotal();
std::vector<std::string> SamplerTopFunctionsMain(const std::vector<FuncRange>& fns,
                                                 const std::vector<AnchorResult>& anchors,
                                                 uintptr_t load_base, int topn = 15);
// 清空采样环（测局部窗口用：先 reset，再跑一段，再 dump）。
void SamplerReset();

// 把已采样的 RIP 归并到锚点函数：每个锚点取 [func, 下一个 func) 区间计数；
// 非锚点区间归到 "<other>"。
struct SampleBucket {
    std::string name;
    uint64_t    samples = 0;
};
std::vector<SampleBucket> SamplerAggregate(const std::vector<AnchorResult>& anchors);
// 取前 topn 个桶（按 samples 降序），返回格式化行。
std::vector<std::string> SamplerTop(const std::vector<AnchorResult>& anchors, int topn = 10);

// 用 .eh_frame 的真实函数边界归并：每行 [sample-fn] 百分比 样本 函数rva 大小 锚点名(无名则 -).
// load_base 用于把运行时地址换成 rva。
std::vector<std::string> SamplerTopFunctions(const std::vector<FuncRange>& fns,
                                             const std::vector<AnchorResult>& anchors,
                                             uintptr_t load_base, int topn = 15);

// 按模块（/proc/self/maps 的 pathname 基名）归并采样，返回 topn 行：
//   [sample-mod] 百分比 样本数 模块名
std::vector<std::string> SamplerTopModules(int topn = 12);

// 对落在 hoi4 之外的样本，用 dladdr 解析到最近符号（libc/libgallium 等），返回 topn 行。
std::vector<std::string> SamplerTopForeign(const std::vector<FuncRange>& fns, int topn = 15);

// 在给定函数区间 [lo,hi) 内做 RIP 级直方图（offset 相对 lo），用于看热点函数内部
// 究竟停在哪条指令上（自旋环 vs 原子操作 vs 计时调用）。
std::vector<std::string> SamplerTopRips(uintptr_t lo, uintptr_t hi, int topn = 10);

}  // namespace lp
