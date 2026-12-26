// accel_algo.cpp
#include "accel_algo.h"

#include <emmintrin.h>

#include <cstring>

namespace lp {

// ---------- #2 ----------
uint32_t FixedSqrtRef(uint32_t v) {
    uint64_t x = static_cast<uint64_t>(v) << 16;  // Q16.16 -> 整数平方根
    uint64_t r = 0;
    uint64_t bit = 1ull << 62;
    while (bit > x) bit >>= 2;
    while (bit) {
        if (x >= r + bit) {
            x -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return static_cast<uint32_t>(r);
}

namespace {
constexpr size_t kSqrtCacheSlots = 1024;

struct SqrtCache {
    uint32_t key[kSqrtCacheSlots] = {};
    uint32_t val[kSqrtCacheSlots] = {};
    uint8_t  has[kSqrtCacheSlots] = {};
};
thread_local SqrtCache t_sqrt_cache;

struct SqrtCacheTag { SqrtCache* p; };
}  // namespace

void FixedSqrtCacheReset() {
    t_sqrt_cache = SqrtCache{};
}

uint32_t FixedSqrtCached(uint32_t v) {
    const size_t idx = (v * 2654435761u) & (kSqrtCacheSlots - 1);
    if (t_sqrt_cache.has[idx] && t_sqrt_cache.key[idx] == v) {
        return t_sqrt_cache.val[idx];
    }
    const uint32_t r = FixedSqrtRef(v);
    t_sqrt_cache.key[idx] = v;
    t_sqrt_cache.val[idx] = r;
    t_sqrt_cache.has[idx] = 1;
    return r;
}

// ---------- #1 ----------
void FourAryIndexedHeap::Clear() {
    h_.clear();
    pos_.clear();
    n_ = 0;
}

void FourAryIndexedHeap::SwapNode(size_t a, size_t b) {
    std::swap(h_[a], h_[b]);
    if (h_[a].val < pos_.size()) pos_[h_[a].val] = static_cast<uint32_t>(a);
    if (h_[b].val < pos_.size()) pos_[h_[b].val] = static_cast<uint32_t>(b);
}

void FourAryIndexedHeap::SiftUp(size_t i) {
    while (i > 1) {
        const size_t p = (i + 2) >> 2;  // 4 叉父节点（1 基：子 = 4p-2..4p+1）
        if (h_[p].key <= h_[i].key) break;
        SwapNode(p, i);
        i = p;
    }
}

void FourAryIndexedHeap::SiftDown(size_t i) {
    for (;;) {
        const size_t c0 = (i << 2) - 2;  // 4 叉首子：4i-2
        if (c0 > n_) return;
        size_t m = c0;
        for (size_t k = 1; k < 4; ++k) {
            const size_t c = c0 + k;
            if (c > n_) break;
            if (h_[c].key < h_[m].key) m = c;
        }
        if (h_[i].key <= h_[m].key) return;
        SwapNode(i, m);
        i = m;
    }
}

void FourAryIndexedHeap::Push(uint64_t key, uint32_t val) {
    if (h_.empty()) h_.push_back(HeapItem{0, 0, 0});  // 1 基：占位 0 号
    if (pos_.size() <= val) pos_.resize(static_cast<size_t>(val) + 1, 0);
    h_.push_back({key, val, 0});
    ++n_;
    pos_[val] = static_cast<uint32_t>(n_);
    SiftUp(n_);
}

bool FourAryIndexedHeap::Pop(uint64_t* key, uint32_t* val) {
    if (n_ == 0) return false;
    if (key) *key = h_[1].key;
    if (val) *val = h_[1].val;
    if (h_[1].val < pos_.size()) pos_[h_[1].val] = 0;
    if (n_ == 1) {
        h_.pop_back();
        n_ = 0;
        return true;
    }
    h_[1] = h_[n_];
    h_.pop_back();
    --n_;
    if (h_[1].val < pos_.size()) pos_[h_[1].val] = 1;
    SiftDown(1);
    return true;
}

bool FourAryIndexedHeap::DecreaseKey(uint32_t val, uint64_t new_key) {
    if (val >= pos_.size()) return false;
    const uint32_t p = pos_[val];
    if (p == 0 || p > n_) return false;
    if (new_key > h_[p].key) return false;  // 只支持减小
    h_[p].key = new_key;
    SiftUp(p);
    return true;
}

// ---------- #8 ----------
uint64_t RobinHoodMap24::Hash(const uint64_t k[3]) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < 3; ++i) {
        h ^= k[i];
        h *= 0x100000001b3ull;
    }
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdull;
    h ^= h >> 33;
    return h;
}

RobinHoodMap24::RobinHoodMap24(size_t cap_pow2)
    : t_(cap_pow2 < 8 ? 8 : cap_pow2) {
    size_t c = 1;
    while (c < t_.size()) c <<= 1;
    t_.assign(c, RhSlot{});
    mask_ = c - 1;
}

bool RobinHoodMap24::Insert(const uint64_t key[3], uint32_t val) {
    size_t i = static_cast<size_t>(Hash(key) & mask_);
    RhSlot cur{};
    std::memcpy(cur.k, key, 24);
    cur.val = val;
    cur.used = 1;
    cur.dist = 0;
    for (;;) {
        if (!t_[i].used) {
            t_[i] = cur;
            ++size_;
            if (cur.dist > probe_max_) probe_max_ = cur.dist;
            return true;
        }
        if (std::memcmp(t_[i].k, cur.k, 24) == 0) {
            t_[i].val = val;
            return false;  // 已存在
        }
        if (t_[i].dist < cur.dist) {
            std::swap(t_[i], cur);
            if (t_[i].dist > probe_max_) probe_max_ = t_[i].dist;
        }
        i = (i + 1) & mask_;
        ++cur.dist;
        if (cur.dist == 0) return false;  // 探针距离溢出（uint8_t 回绕）
    }
}

bool RobinHoodMap24::Find(const uint64_t key[3], uint32_t* val) const {
    size_t i = static_cast<size_t>(Hash(key) & mask_);
    uint8_t d = 0;
    for (;;) {
        const RhSlot& s = t_[i];
        if (!s.used) return false;
        if (d > s.dist) return false;  // 探针提前终止
        if (std::memcmp(s.k, key, 24) == 0) {
            if (val) *val = s.val;
            return true;
        }
        i = (i + 1) & mask_;
        ++d;
    }
}

// ---------- SSE2 ----------
bool Sse2AnyNonZero(const uint32_t* a, size_t n) {
    size_t i = 0;
    if (n >= 4) {
        __m128i acc = _mm_setzero_si128();
        for (; i + 4 <= n; i += 4) {
            acc = _mm_or_si128(acc, _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + i)));
        }
        if (_mm_movemask_epi8(_mm_cmpeq_epi32(acc, _mm_setzero_si128())) != 0xFFFF) return true;
    }
    for (; i < n; ++i) {
        if (a[i] != 0) return true;
    }
    return false;
}

uint32_t Sse2OrReduce(const uint32_t* a, size_t n) {
    size_t i = 0;
    uint32_t r = 0;
    if (n >= 4) {
        __m128i acc = _mm_setzero_si128();
        for (; i + 4 <= n; i += 4) {
            acc = _mm_or_si128(acc, _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + i)));
        }
        alignas(16) uint32_t tmp[4];
        _mm_store_si128(reinterpret_cast<__m128i*>(tmp), acc);
        r = tmp[0] | tmp[1] | tmp[2] | tmp[3];
    }
    for (; i < n; ++i) r |= a[i];
    return r;
}

}  // namespace lp
