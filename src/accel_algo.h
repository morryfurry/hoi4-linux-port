// accel_algo.h — #1/#2/#4/#8 的纯算法内核（Linux 原生、可单测；锚点接入后直接挂 hook）。
// 算法语义按原项目 README_CN 的描述逐条实现，不含任何 Windows API。
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lp {

// ---- #2：CFixedPoint::Sqrt 的 1024 槽无锁 TLS 缓存（值域 uint32 Q16.16）----
uint32_t FixedSqrtRef(uint32_t v);      // 参考实现：isqrt(v << 16)
uint32_t FixedSqrtCached(uint32_t v);   // 直接映射 1024 槽 thread_local 缓存
void FixedSqrtCacheReset();

// ---- #1：4 叉索引最小堆（16 字节紧凑键）----
struct HeapItem {
    uint64_t key;
    uint32_t val;
    uint32_t pad;
};
class FourAryIndexedHeap {
public:
    void Clear();
    void Push(uint64_t key, uint32_t val);
    bool Pop(uint64_t* key, uint32_t* val);
    bool DecreaseKey(uint32_t val, uint64_t new_key);
    size_t Size() const { return n_; }
    void Reserve(size_t n) { h_.reserve(n + 1); }

private:
    std::vector<HeapItem> h_;   // 1 基
    std::vector<uint32_t> pos_; // val → 下标+1（0 不在堆）
    size_t n_ = 0;
    void SiftUp(size_t i);
    void SiftDown(size_t i);
    void SwapNode(size_t a, size_t b);
};

// ---- #8：Robin-Hood 开放寻址表（24 字节键，零压栈探针）----
struct RhSlot {
    uint64_t k[3];
    uint32_t val;
    uint8_t used;
    uint8_t dist;
    uint16_t pad;
};
class RobinHoodMap24 {
public:
    explicit RobinHoodMap24(size_t cap_pow2 = 1024);
    bool Insert(const uint64_t key[3], uint32_t val);
    bool Find(const uint64_t key[3], uint32_t* val) const;
    size_t Size() const { return size_; }
    uint32_t ProbeMax() const { return probe_max_; }

private:
    static uint64_t Hash(const uint64_t k[3]);
    std::vector<RhSlot> t_;
    size_t mask_ = 0;
    size_t size_ = 0;
    mutable uint32_t probe_max_ = 0;
};

// ---- #4/#8：4 路 SSE2 扫描（零块快跳/按位或归约）----
bool Sse2AnyNonZero(const uint32_t* a, size_t n);
uint32_t Sse2OrReduce(const uint32_t* a, size_t n);

}  // namespace lp
