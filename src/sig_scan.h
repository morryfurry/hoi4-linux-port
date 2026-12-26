// sig_scan.h — AOB 特征码扫描（ELF .text 版本）。
// 对应原项目 sig_engine::PeView / BuildUnifiedCodeIndex 的最小替代：
//   - 支持 IDA 风格 "48 8B 05 ?? ?? ?? ??" 模式
//   - 支持 2 字节稀缺锚点索引，避免全段重复扫
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace lp {

struct Pattern {
    std::string          name;
    std::vector<uint8_t> bytes;   // 长度 = mask.size()
    std::vector<uint8_t> mask;    // 1 = 参与比较，0 = 通配
    bool valid() const { return !bytes.empty() && bytes.size() == mask.size(); }
    size_t fixed_count() const;
};

// 解析 "48 8B 05 ?? ?? ?? ?? 89" 或 "488B05????????89"（无空格亦可）。
// 解析失败返回 valid()==false 的对象（name 保留）。
Pattern ParsePattern(const char* ida_pattern);

// 在 [start, start+len) 中找第 n 个匹配（0 起）；找不到返回 0。
uintptr_t FindNth(const uint8_t* start, size_t len, const Pattern& p, size_t n = 0);
// 第一个匹配。
uintptr_t FindFirst(const uint8_t* start, size_t len, const Pattern& p);

// 锚点索引：选定模式里最长的固定字节串（优先 2 字节），
// 预扫一次 .text 建 hash → 位置列表，之后每次 Find 只查候选。
class AnchorIndex {
 public:
    bool Build(const uint8_t* start, size_t len, const Pattern& p);
    uintptr_t Find(size_t n = 0) const;
    size_t candidates_scanned(size_t n = 0) const;
 private:
    const uint8_t* start_ = nullptr;
    size_t len_ = 0;
    Pattern pat_;
    size_t anchor_off_ = 0;
    std::unordered_map<uint32_t, std::vector<uint32_t>> map_;
    bool built_ = false;
};

}  // namespace lp
