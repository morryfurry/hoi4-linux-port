// accel_sched.cpp — #9/#16 内核。
#include "accel_sched.h"

#include <cpuid.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <numeric>
#include <unordered_map>

namespace lp {

bool CpuHasWaitpkg() {
    unsigned eax = 0, ebx = 0, ecx = 0, edx = 0;
    if (!__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx)) return false;
    return (ecx >> 5) & 1u;  // CPUID.7.0:ECX.WAITPKG[bit 5]
}

void WaitBarrier(uint32_t ns) {
    // WAITPKG 的 tpause 需要 EDX:EAX 为 TSC deadline，纳秒换算依赖 TSC 频率；
    // 纯用户态下用 pause 循环等价让出流水线，不依赖 MSR 允许位。
    if (CpuHasWaitpkg()) {
        for (uint32_t i = 0; i < ns / 64 + 1; ++i) __asm__ __volatile__("pause");
        return;
    }
    for (uint32_t i = 0; i < ns / 100 + 1; ++i) __asm__ __volatile__("pause");
}

WorkStealDeque::WorkStealDeque(size_t cap_pow2) {
    size_t c = 1;
    while (c < cap_pow2) c <<= 1;
    buf_.assign(c, 0);
    mask_ = c - 1;
}

void WorkStealDeque::Push(uint64_t v) {
    const uint64_t b = bottom_;
    buf_[b & mask_] = v;
    std::atomic_thread_fence(std::memory_order_release);
    bottom_ = b + 1;
}

bool WorkStealDeque::Pop(uint64_t* v) {
    const uint64_t b = bottom_;
    if (b == top_) return false;
    const uint64_t nb = b - 1;
    bottom_ = nb;
    std::atomic_thread_fence(std::memory_order_seq_cst);
    if (top_ <= nb) {
        if (v) *v = buf_[nb & mask_];
        return true;
    }
    bottom_ = top_;
    return false;
}

bool WorkStealDeque::Steal(uint64_t* v) {
    const uint64_t t = top_;
    std::atomic_thread_fence(std::memory_order_acquire);
    if (t < bottom_) {
        if (v) *v = buf_[t & mask_];
        top_ = t + 1;
        return true;
    }
    return false;
}

size_t WorkStealDeque::Size() const { return static_cast<size_t>(bottom_ - top_); }

LptAssign LptSchedule(const std::vector<uint64_t>& costs, int workers) {
    LptAssign out;
    out.worker.assign(costs.size(), 0);
    if (workers <= 0) workers = 1;
    std::vector<uint32_t> order(costs.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
              [&](uint32_t a, uint32_t b) { return costs[a] > costs[b]; });
    std::vector<uint64_t> load(static_cast<size_t>(workers), 0);
    for (uint32_t idx : order) {
        size_t best = 0;
        for (size_t w = 1; w < load.size(); ++w)
            if (load[w] < load[best]) best = w;
        out.worker[idx] = static_cast<uint32_t>(best);
        load[best] += costs[idx];
    }
    out.makespan = load.empty() ? 0 : *std::max_element(load.begin(), load.end());
    return out;
}

FuncIndex::FuncIndex(std::vector<FuncRange> ranges) : v_(std::move(ranges)) {
    std::sort(v_.begin(), v_.end(),
              [](const FuncRange& a, const FuncRange& b) { return a.start < b.start; });
}

const FuncRange* FuncIndex::Find(uintptr_t addr) const {
    size_t lo = 0, hi = v_.size();
    while (lo < hi) {
        const size_t mid = (lo + hi) >> 1;
        if (v_[mid].start <= addr) lo = mid + 1;
        else hi = mid;
    }
    if (lo == 0) return nullptr;
    const FuncRange& f = v_[lo - 1];
    return (addr >= f.start && addr < f.end) ? &f : nullptr;
}

CallGraphCsr BuildCallGraph(uint32_t n,
                            const std::vector<std::pair<uint32_t, uint32_t>>& edges) {
    CallGraphCsr g;
    g.head.assign(n + 1, 0);
    for (const auto& e : edges) if (e.first < n) ++g.head[e.first + 1];
    for (uint32_t i = 0; i < n; ++i) g.head[i + 1] += g.head[i];
    g.edges.assign(edges.size(), 0);
    std::vector<uint32_t> cur = g.head;
    for (const auto& e : edges) {
        if (e.first >= n) continue;
        g.edges[cur[e.first]++] = e.second;
    }
    return g;
}

RareAnchor FindRarestPrefix(const uint8_t* data, size_t n) {
    RareAnchor r;
    if (n < 2) return r;
    // 统计 65536 个 2 字节前缀的出现次数（用哈希表避免 256KB 栈）
    std::unordered_map<uint16_t, uint32_t> cnt;
    cnt.reserve(4096);
    for (size_t i = 0; i + 2 <= n; i += 2) {
        const uint16_t p = static_cast<uint16_t>(data[i] | (data[i + 1] << 8));
        ++cnt[p];
    }
    uint32_t best = 0xFFFFFFFFu;
    for (const auto& kv : cnt) {
        if (kv.second < best) { best = kv.second; r.prefix = kv.first; r.count = kv.second; r.found = true; }
    }
    return r;
}

}  // namespace lp
