// accel_sim.cpp — #1–#8 Linux 原生内核实现。
#include "accel_sim.h"

#include <emmintrin.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace lp {

// ================= #1 =================
SupplyWitnessCache::SupplyWitnessCache(size_t capacity) : capacity_(capacity) {
    map_.reserve(capacity_);
}

void SupplyWitnessCache::Clear() {
    map_.clear();
    hits_ = misses_ = 0;
}

void SupplyWitnessCache::SetGraphHash(const uint64_t h[2]) {
    if (h[0] != graph_hash_[0] || h[1] != graph_hash_[1]) {
        graph_hash_[0] = h[0];
        graph_hash_[1] = h[1];
        map_.clear();
    }
}

void SupplyWitnessCache::Put(uint32_t country, uint32_t node, uint32_t pred, uint64_t dist) {
    if (map_.size() >= capacity_ && capacity_ > 0) {
        // 简单淘汰：清掉一半（真实项目是代数戳；这里保留语义）
        map_.clear();
    }
    map_[Key(country, node)] = SupplyWitness{pred, dist, gen_};
}

bool SupplyWitnessCache::Lookup(uint32_t country, uint32_t node, uint32_t* pred,
                                uint64_t* dist) const {
    auto it = map_.find(Key(country, node));
    if (it == map_.end() || it->second.gen != gen_) {
        ++misses_;
        return false;
    }
    ++hits_;
    if (pred) *pred = it->second.pred;
    if (dist) *dist = it->second.dist;
    return true;
}

ScatterDiff DiffScatter(const uint8_t* oldv, const uint8_t* newv, size_t n) {
    ScatterDiff d{0, 0, 0};
    size_t i = 0;
    while (i < n && oldv[i] == newv[i]) ++i;
    if (i == n) return d;
    d.first = i;
    size_t j = n;
    while (j > i && oldv[j - 1] == newv[j - 1]) --j;
    d.last = j;
    for (size_t k = i; k < j; ++k) if (oldv[k] != newv[k]) ++d.changed;
    return d;
}

size_t ApplyScatterDiff(const uint8_t* src, uint8_t* dst, const ScatterDiff& d, size_t n) {
    const size_t hi = d.last > n ? n : d.last;
    size_t written = 0;
    for (size_t i = d.first; i < hi; ++i) {
        if (dst[i] != src[i]) { dst[i] = src[i]; ++written; }
    }
    return written;
}

namespace {
constexpr size_t kSupplyBufFloats = 4096;
struct SupplyBufTls {
    float* free_list[16] = {};
    int nfree = 0;
};
thread_local SupplyBufTls t_supply_bufs;
}  // namespace

float* SupplyBufAcquire(size_t n) {
    if (n > kSupplyBufFloats) return new float[n];
    if (t_supply_bufs.nfree > 0) return t_supply_bufs.free_list[--t_supply_bufs.nfree];
    return new float[kSupplyBufFloats];
}

void SupplyBufRelease(float* p) {
    if (!p) return;
    if (t_supply_bufs.nfree < 16) t_supply_bufs.free_list[t_supply_bufs.nfree++] = p;
    else delete[] p;
}

// ================= #2 =================
float MotorizationFactorSingle(const uint8_t* motor, const float* weight, size_t n) {
    double num = 0.0, den = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double w = weight[i];
        num += w * static_cast<double>(motor[i]);
        den += w;
    }
    return den > 0.0 ? static_cast<float>(num / den) : 0.0f;
}

float MotorizationFactorRef(const uint8_t* motor, const float* weight, size_t n) {
    double num = 0.0, den = 0.0;
    for (size_t i = 0; i < n; ++i) den += weight[i];
    for (size_t i = 0; i < n; ++i) num += weight[i] * motor[i];
    return den > 0.0 ? static_cast<float>(num / den) : 0.0f;
}

double SupplyScoreClosedForm(double x) {
    // 高斯闭式：sum_{k=0}^{n-1} k = n(n-1)/2 的连续形式（替代逐项迭代）
    if (x <= 0.0) return 0.0;
    return x * (x - 1.0) * 0.5;
}

double SupplyScoreIterative(double x) {
    double s = 0.0;
    const long long n = static_cast<long long>(x);
    for (long long k = 0; k < n; ++k) s += static_cast<double>(k);
    return s;
}

bool SupplyScoreMemo::Lookup(uint32_t node, uint32_t gen, uint32_t* out) const {
    const size_t idx = (static_cast<size_t>(node) * 2654435761u) & 1023u;
    const Slot& s = s_[idx];
    if (s.used && s.node == node && s.gen == gen) {
        if (out) *out = s.val;
        return true;
    }
    return false;
}

void SupplyScoreMemo::Store(uint32_t node, uint32_t gen, uint32_t val) {
    const size_t idx = (static_cast<size_t>(node) * 2654435761u) & 1023u;
    s_[idx] = Slot{node, gen, val, true};
}

// ================= #3 =================
void BundleCoalescer::Begin() { ++depth_; }

void BundleCoalescer::End() {
    if (depth_ <= 0) return;
    if (--depth_ == 0) {
        ++flushes_;
        pending_.clear();
        seen_.clear();
    }
}

void BundleCoalescer::Add(uint32_t province) {
    if (seen_.emplace(province, 1).second) {
        pending_.push_back(province);
    } else {
        ++merged_;
    }
}

std::vector<uint32_t> BundleCoalescer::Take() {
    std::vector<uint32_t> out;
    out.swap(pending_);
    seen_.clear();
    return out;
}

void DiploTargetSet::Add(uint32_t id) {
    if (seen_.emplace(id, 1).second) v_.push_back(id);
}

bool DiploTargetSet::Contains(uint32_t id) const {
    return seen_.find(id) != seen_.end();
}

// ================= #4 =================
uint64_t AirPowerFold(const uint32_t* a, size_t n) {
    uint64_t s0 = 0, s1 = 0, s2 = 0, s3 = 0;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        s0 += a[i];
        s1 += a[i + 1];
        s2 += a[i + 2];
        s3 += a[i + 3];
    }
    uint64_t s = s0 + s1 + s2 + s3;
    for (; i < n; ++i) s += a[i];
    return s;
}

void OrderGroupIndex::SetOwner(uint32_t group, uint32_t owner) { map_[group] = owner; }

bool OrderGroupIndex::FindOwner(uint32_t group, uint32_t* owner) const {
    auto it = map_.find(group);
    if (it == map_.end()) return false;
    if (owner) *owner = it->second;
    return true;
}

uint32_t UnitStatAccumSse2(const uint32_t* a, size_t n) {
    uint32_t sum = 0;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + i));
        if (_mm_movemask_epi8(_mm_cmpeq_epi32(v, _mm_setzero_si128())) == 0xFFFF) continue;
        const __m128i s = _mm_srli_si128(v, 8);
        __m128i t = _mm_add_epi32(v, s);
        t = _mm_add_epi32(t, _mm_srli_si128(t, 4));
        sum += static_cast<uint32_t>(_mm_cvtsi128_si32(t));
    }
    for (; i < n; ++i) sum += a[i];
    return sum;
}

void EquipmentStockpileIndex::Add(uint32_t equip, int64_t count) { map_[equip] += count; }

int64_t EquipmentStockpileIndex::Get(uint32_t equip) const {
    auto it = map_.find(equip);
    return it == map_.end() ? 0 : it->second;
}

void EquipmentStockpileIndex::Sweep(int64_t threshold) {
    for (auto it = map_.begin(); it != map_.end();) {
        if (it->second <= threshold) it = map_.erase(it);
        else ++it;
    }
}

size_t UnitSweep(uint8_t* alive, size_t n) {
    size_t w = 0;
    for (size_t r = 0; r < n; ++r) {
        if (alive[r]) { if (w != r) alive[w] = alive[r]; ++w; }
    }
    return w;
}

// ================= #5 =================
uint32_t TechShareCache::Get(uint32_t faction, uint32_t day) {
    const uint64_t k = (static_cast<uint64_t>(faction) << 32) | day;
    auto it = map_.find(k);
    return it == map_.end() ? 0xFFFFFFFFu : it->second;
}

void TechShareCache::Set(uint32_t faction, uint32_t day, uint32_t count) {
    const uint64_t k = (static_cast<uint64_t>(faction) << 32) | day;
    map_[k] = count;
}

TradeSyncResult TradeSyncDiff(const std::vector<uint32_t>& old_ids,
                              const std::vector<uint32_t>& new_ids) {
    TradeSyncResult r;
    std::unordered_map<uint32_t, uint8_t> oldset;
    oldset.reserve(old_ids.size() * 2 + 1);
    for (uint32_t x : old_ids) oldset[x] = 1;
    std::unordered_map<uint32_t, uint8_t> newset;
    newset.reserve(new_ids.size() * 2 + 1);
    for (uint32_t x : new_ids) newset[x] = 1;
    for (uint32_t x : new_ids) if (!oldset.count(x)) r.added.push_back(x);
    for (uint32_t x : old_ids) if (!newset.count(x)) r.removed.push_back(x);
    return r;
}

uint32_t FindOverlordChain(const uint32_t* parent, size_t n, uint32_t start,
                           size_t max_steps) {
    uint32_t cur = start;
    for (size_t step = 0; step < max_steps && cur < n; ++step) {
        const uint32_t p = parent[cur];
        if (p == cur || p >= n) return cur;
        cur = p;
    }
    return cur;
}

// ================= #6 =================
void SerialUpdateQueue::Push(uint32_t key) {
    if (seen_.emplace(key, 1).second) q_.push_back(key);
}

size_t SerialUpdateQueue::Drain(std::vector<uint32_t>* out) {
    std::vector<uint32_t> v;
    v.swap(q_);
    seen_.clear();
    if (out) *out = v;
    return v.size();
}

bool AiTemplateCache::Lookup(uint64_t key, uint32_t* out) const {
    auto it = m_.find(key);
    if (it == m_.end()) return false;
    if (out) *out = it->second;
    return true;
}

void AiTemplateCache::Store(uint64_t key, uint32_t val) { m_[key] = val; }

std::vector<uint32_t> UiTreePreorder(const std::vector<uint32_t>& first_child,
                                     const std::vector<uint32_t>& next_sibling,
                                     uint32_t root) {
    std::vector<uint32_t> out;
    if (root >= first_child.size()) return out;
    std::vector<uint32_t> stack;
    stack.push_back(root);
    while (!stack.empty()) {
        const uint32_t n = stack.back();
        stack.pop_back();
        out.push_back(n);
        std::vector<uint32_t> kids;
        for (uint32_t c = first_child[n]; c != 0xFFFFFFFFu && c < first_child.size();
             c = next_sibling[c]) {
            kids.push_back(c);
            if (kids.size() > 1u << 20) break;
        }
        for (auto it = kids.rbegin(); it != kids.rend(); ++it) stack.push_back(*it);
    }
    return out;
}

int64_t StockpileSaturatingAdd(int64_t a, int64_t b, int64_t cap) {
    const __int128 s = static_cast<__int128>(a) + b;
    if (s > cap) return cap;
    if (s < -cap) return -cap;
    return static_cast<int64_t>(s);
}

// ================= #8 =================
void ModifierShadow::Write(uint32_t id, int32_t v) {
    Entry& e = this->e[id & (kSlots - 1)];
    const uint32_t s = e.seq;
    e.seq = s + 1;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    e.value = v;
    e.id = id;
    e.seq = s + 2;
}

bool ModifierShadow::Read(uint32_t id, int32_t* out) const {
    const Entry& e = this->e[id & (kSlots - 1)];
    const uint32_t s1 = __atomic_load_n(&e.seq, __ATOMIC_ACQUIRE);
    if (s1 & 1u) return false;
    const uint32_t eid = e.id;
    const int32_t v = e.value;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    const uint32_t s2 = __atomic_load_n(&e.seq, __ATOMIC_ACQUIRE);
    if (s1 != s2 || eid != id) return false;
    if (out) *out = v;
    return true;
}

void ModifierShadow::Clear() {
    for (size_t i = 0; i < kSlots; ++i) e[i] = Entry{};
}

uint64_t HashedStrIndex::Hash(const std::string& s) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 0x100000001b3ull;
    }
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdull;
    h ^= h >> 33;
    return h;
}

HashedStrIndex::HashedStrIndex(size_t cap_pow2) {
    size_t c = 1;
    while (c < cap_pow2) c <<= 1;
    t_.assign(c, Slot{});
    mask_ = c - 1;
}

void HashedStrIndex::Insert(const std::string& s, uint32_t id) {
    const uint64_t h = Hash(s);
    size_t i = static_cast<size_t>(h & mask_);
    for (size_t k = 0; k < t_.size(); ++k) {
        Slot& sl = t_[i];
        if (!sl.used) { sl = Slot{h, id, true}; ++size_; return; }
        if (sl.h == h) { sl.id = id; return; }
        i = (i + 1) & mask_;
    }
}

bool HashedStrIndex::Find(const std::string& s, uint32_t* id) const {
    const uint64_t h = Hash(s);
    size_t i = static_cast<size_t>(h & mask_);
    for (size_t k = 0; k < t_.size(); ++k) {
        const Slot& sl = t_[i];
        if (!sl.used) return false;
        if (sl.h == h) { if (id) *id = sl.id; return true; }
        i = (i + 1) & mask_;
    }
    return false;
}

uint64_t Fnv1aSw(const void* data, size_t n) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        uint64_t w;
        std::memcpy(&w, p + i, 8);
        h ^= w;
        h *= 0x100000001b3ull;
        h ^= h >> 29;
    }
    for (; i < n; ++i) { h ^= p[i]; h *= 0x100000001b3ull; }
    return h;
}

void SeqLockTokenTable::Put(uint32_t id, const std::string& token) {
    Slot& s = slots_[id & 255u];
    s.seq = s.seq + 1;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    s.id = id;
    s.token = token;
    s.used = true;
    s.seq = s.seq + 1;
}

bool SeqLockTokenTable::Get(uint32_t id, std::string* out) const {
    const Slot& s = slots_[id & 255u];
    const uint32_t s1 = __atomic_load_n(&s.seq, __ATOMIC_ACQUIRE);
    if (s1 & 1u) return false;
    if (!s.used || s.id != id) return false;
    if (out) *out = s.token;
    const uint32_t s2 = __atomic_load_n(&s.seq, __ATOMIC_ACQUIRE);
    return s1 == s2;
}

}  // namespace lp
