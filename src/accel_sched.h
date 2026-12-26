// accel_sched.h — #9 剩余（WAITPKG 屏障 / 无锁工作窃取 / 双端 LPT 调度）
//                 + #16 剩余（统一代码索引 / 调用图 CSR / 稀缺 2 字节锚点索引）。
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "fn_bounds.h"

namespace lp {

// ---- #9：WAITPKG（tpause）检测 + 退避屏障 ----
bool CpuHasWaitpkg();
void WaitBarrier(uint32_t ns);  // 有 WAITPKG 用 tpause，否则 pause 循环

// ---- #9：无锁工作窃取 deque（owner push/pop，thief steal）----
class WorkStealDeque {
public:
    explicit WorkStealDeque(size_t cap_pow2 = 1024);
    void Push(uint64_t v);
    bool Pop(uint64_t* v);
    bool Steal(uint64_t* v);
    size_t Size() const;

private:
    std::vector<uint64_t> buf_;
    size_t mask_ = 0;
    uint64_t bottom_ = 0;
    uint64_t top_ = 0;
};

// ---- #9：双端 LPT 调度（异构 Q||Cmax）----
struct LptAssign {
    std::vector<uint32_t> worker;  // 每个任务分到的 worker
    uint64_t makespan = 0;
};
LptAssign LptSchedule(const std::vector<uint64_t>& costs, int workers);

// ---- #16：统一代码索引（区间 → 函数）----
class FuncIndex {
public:
    explicit FuncIndex(std::vector<FuncRange> ranges);
    const FuncRange* Find(uintptr_t addr) const;
    size_t Size() const { return v_.size(); }

private:
    std::vector<FuncRange> v_;
};

// ---- #16：调用图 CSR ----
struct CallGraphCsr {
    std::vector<uint32_t> head;  // n+1
    std::vector<uint32_t> edges;
    uint32_t OutDegree(uint32_t n) const { return head[n + 1] - head[n]; }
};
CallGraphCsr BuildCallGraph(uint32_t n, const std::vector<std::pair<uint32_t, uint32_t>>& edges);

// ---- #16：稀缺 2 字节锚点索引（找出现次数最少的前缀）----
struct RareAnchor {
    uint16_t prefix = 0;
    uint32_t count = 0;
    bool found = false;
};
RareAnchor FindRarestPrefix(const uint8_t* data, size_t n);

}  // namespace lp
