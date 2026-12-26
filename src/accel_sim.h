// accel_sim.h — 原项目 #1–#8 的 Linux 原生内核（纯算法、可单测，不依赖 Windows API）。
// 每个内核按原项目 README_CN 的语义重新实现；入口钩子由 preload_main 在锚点解析后接入。
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace lp {

// ===== #1 P-WCH 补给 Dijkstra 见证缓存 =====
struct SupplyWitness {
    uint32_t pred = 0;
    uint64_t dist = 0;
    uint32_t gen = 0;
};
class SupplyWitnessCache {
public:
    explicit SupplyWitnessCache(size_t capacity = 1u << 16);
    void SetGraphHash(const uint64_t h[2]);  // 图内容变化 → 清空
    void BeginGeneration(uint32_t gen) { gen_ = gen; }
    void Put(uint32_t country, uint32_t node, uint32_t pred, uint64_t dist);
    bool Lookup(uint32_t country, uint32_t node, uint32_t* pred, uint64_t* dist) const;
    uint64_t hits() const { return hits_; }
    uint64_t misses() const { return misses_; }
    void Clear();
    size_t Size() const { return map_.size(); }

private:
    static uint64_t Key(uint32_t country, uint32_t node) {
        return (static_cast<uint64_t>(country) << 32) | node;
    }
    std::unordered_map<uint64_t, SupplyWitness> map_;
    size_t capacity_ = 0;
    uint32_t gen_ = 0;
    uint64_t graph_hash_[2] = {0, 0};
    mutable uint64_t hits_ = 0, misses_ = 0;
};

// 海军散射差分：只回写变化区间
struct ScatterDiff {
    size_t first = 0;
    size_t last = 0;   // 不含
    size_t changed = 0;
};
ScatterDiff DiffScatter(const uint8_t* oldv, const uint8_t* newv, size_t n);
size_t ApplyScatterDiff(const uint8_t* src, uint8_t* dst, const ScatterDiff& d, size_t n);

// 补给缓冲池（TLS 复用 float 缓冲，替代每次 new/delete）
float* SupplyBufAcquire(size_t n);
void SupplyBufRelease(float* p);

// ===== #2 补给计分 / 摩托化 / 定点 Sqrt =====
// 单趟 SSE2 加权摩托化系数（reference 双趟对比用）
float MotorizationFactorSingle(const uint8_t* motor, const float* weight, size_t n);
float MotorizationFactorRef(const uint8_t* motor, const float* weight, size_t n);
// O(1) 高斯闭式（替代迭代累加）
double SupplyScoreClosedForm(double x);
double SupplyScoreIterative(double x);
// 1024 槽 TLS 记分缓存
class SupplyScoreMemo {
public:
    bool Lookup(uint32_t node, uint32_t gen, uint32_t* out) const;
    void Store(uint32_t node, uint32_t gen, uint32_t val);

private:
    struct Slot { uint32_t node = 0, gen = 0, val = 0; bool used = false; };
    Slot s_[1024];
};

// ===== #3 和会 / 国家崩裂战区批处理 =====
class BundleCoalescer {
public:
    void Begin();
    void End();
    bool InBundle() const { return depth_ > 0; }
    void Add(uint32_t province);
    size_t Pending() const { return pending_.size(); }
    std::vector<uint32_t> Take();  // 取出并清空
    uint64_t Merged() const { return merged_; }
    uint64_t Flushes() const { return flushes_; }

private:
    int depth_ = 0;
    std::vector<uint32_t> pending_;
    std::unordered_map<uint32_t, uint8_t> seen_;
    uint64_t merged_ = 0, flushes_ = 0;
};

// 外交目标采集去重
class DiploTargetSet {
public:
    void Add(uint32_t id);
    bool Contains(uint32_t id) const;
    size_t Size() const { return v_.size(); }
    const std::vector<uint32_t>& Items() const { return v_; }

private:
    std::vector<uint32_t> v_;
    std::unordered_map<uint32_t, uint8_t> seen_;
};

// ===== #4 战略空军 / 战线命令组 / 部队属性 / 装备库存 / 单位扫清 =====
uint64_t AirPowerFold(const uint32_t* a, size_t n);  // 4 路展开求和
class OrderGroupIndex {
public:
    void SetOwner(uint32_t group, uint32_t owner);
    bool FindOwner(uint32_t group, uint32_t* owner) const;
    size_t Size() const { return map_.size(); }

private:
    std::unordered_map<uint32_t, uint32_t> map_;
};
// 78 项稀疏属性：SSE2 跳过全零块
uint32_t UnitStatAccumSse2(const uint32_t* a, size_t n);
class EquipmentStockpileIndex {
public:
    void Add(uint32_t equip, int64_t count);
    int64_t Get(uint32_t equip) const;
    void Sweep(int64_t threshold);  // 清掉低于阈值的条目
    size_t Size() const { return map_.size(); }

private:
    std::unordered_map<uint32_t, int64_t> map_;
};
size_t UnitSweep(uint8_t* alive, size_t n);  // 把 alive[i]==0 的压缩掉，返回存活数

// ===== #5 国家 / 地区 / 科研共享 / 资源 / 贸易 / 宗主链 =====
class TechShareCache {
public:
    uint32_t Get(uint32_t faction, uint32_t day);
    void Set(uint32_t faction, uint32_t day, uint32_t count);

private:
    std::unordered_map<uint64_t, uint32_t> map_;
};
// 贸易同步：旧集合 → 新集合的增删（O(S)）
struct TradeSyncResult {
    std::vector<uint32_t> added;
    std::vector<uint32_t> removed;
};
TradeSyncResult TradeSyncDiff(const std::vector<uint32_t>& old_ids,
                              const std::vector<uint32_t>& new_ids);
// 宗主链：带环检测
uint32_t FindOverlordChain(const uint32_t* parent, size_t n, uint32_t start,
                           size_t max_steps = 64);

// ===== #6 串行更新 / AI 模板 / 脚本外交 / 2D UI 树 / 库存护盾 =====
class SerialUpdateQueue {
public:
    void Push(uint32_t key);
    size_t Drain(std::vector<uint32_t>* out);  // 去重后按入队顺序返回
    size_t Size() const { return q_.size(); }

private:
    std::vector<uint32_t> q_;
    std::unordered_map<uint32_t, uint8_t> seen_;
};
class AiTemplateCache {
public:
    bool Lookup(uint64_t key, uint32_t* out) const;
    void Store(uint64_t key, uint32_t val);
    size_t Size() const { return m_.size(); }

private:
    std::unordered_map<uint64_t, uint32_t> m_;
};
// 2D UI 树：迭代 DFS 先序（避免递归爆栈）
std::vector<uint32_t> UiTreePreorder(const std::vector<uint32_t>& first_child,
                                     const std::vector<uint32_t>& next_sibling,
                                     uint32_t root);
// 库存防崩：饱和加法
int64_t StockpileSaturatingAdd(int64_t a, int64_t b, int64_t cap);

// ===== #8 J-ZMC 修正影子 / 无提示 AddToModifier / 哈希字符串 / SeqLock =====
struct ModifierShadow {
    static constexpr size_t kSlots = 8192;
    struct Entry {
        uint32_t seq = 0;
        int32_t value = 0;
        uint32_t id = 0;
        uint32_t pad = 0;
    };
    Entry e[kSlots];

    void Write(uint32_t id, int32_t v);       // seqlock 写
    bool Read(uint32_t id, int32_t* out) const;  // seqlock 读，冲突重试
    void Clear();
};
class HashedStrIndex {
public:
    explicit HashedStrIndex(size_t cap_pow2 = 1024);
    void Insert(const std::string& s, uint32_t id);
    bool Find(const std::string& s, uint32_t* id) const;
    size_t Size() const { return size_; }

private:
    struct Slot { uint64_t h = 0; uint32_t id = 0; bool used = false; };
    std::vector<Slot> t_;
    size_t mask_ = 0, size_ = 0;
    static uint64_t Hash(const std::string& s);
};
uint64_t Fnv1aSw(const void* data, size_t n);  // 展开 + 8 字节块
class SeqLockTokenTable {
public:
    void Put(uint32_t id, const std::string& token);
    bool Get(uint32_t id, std::string* out) const;

private:
    struct Slot { uint32_t seq = 0; uint32_t id = 0; std::string token; bool used = false; };
    Slot slots_[256];
};

}  // namespace lp
