// sig_scan.cpp
#include "sig_scan.h"

#include <cctype>
#include <cstring>

namespace lp {

namespace {

int HexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool MatchAt(const uint8_t* base, const Pattern& p, size_t off) {
    for (size_t i = 0; i < p.bytes.size(); ++i) {
        if (p.mask[i] && base[off + i] != p.bytes[i]) return false;
    }
    return true;
}

}  // namespace

size_t Pattern::fixed_count() const {
    size_t n = 0;
    for (uint8_t m : mask) n += (m != 0);
    return n;
}

Pattern ParsePattern(const char* ida_pattern) {
    Pattern p;
    if (!ida_pattern) return p;
    std::string tok;
    auto flush = [&]() {
        if (tok.empty()) return;
        if (tok == "??" || tok == "?" || tok == "**") {
            p.bytes.push_back(0);
            p.mask.push_back(0);
        } else {
            // 单字符 "?" 开头/结尾按半字节通配处理：简化：?? 才算通配，
            // 其它必须两位十六进制。
            int hi = HexVal(tok[0]);
            int lo = tok.size() >= 2 ? HexVal(tok[1]) : -1;
            if (hi < 0 || lo < 0) {
                p.bytes.clear();
                p.mask.clear();
                return;
            }
            p.bytes.push_back(static_cast<uint8_t>((hi << 4) | lo));
            p.mask.push_back(1);
        }
        tok.clear();
    };
    for (const char* s = ida_pattern; *s; ++s) {
        char c = *s;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') { flush(); continue; }
        tok.push_back(c);
        if (tok.size() == 2) flush();
    }
    flush();
    if (p.bytes.empty()) p.bytes.clear();
    return p;
}

uintptr_t FindNth(const uint8_t* start, size_t len, const Pattern& p, size_t n) {
    if (!start || !p.valid() || p.bytes.size() > len) return 0;
    const size_t m = p.bytes.size();
    size_t limit = len - m;
    size_t seen = 0;
    for (size_t i = 0; i <= limit; ++i) {
        if (!MatchAt(start, p, i)) continue;
        if (seen++ == n) return reinterpret_cast<uintptr_t>(start + i);
    }
    return 0;
}

uintptr_t FindFirst(const uint8_t* start, size_t len, const Pattern& p) {
    return FindNth(start, len, p, 0);
}

bool AnchorIndex::Build(const uint8_t* start, size_t len, const Pattern& p) {
    if (!start || !p.valid() || p.bytes.size() < 2) return false;
    start_ = start;
    len_ = len;
    pat_ = p;
    built_ = false;
    map_.clear();

    // 选一段最长的连续固定字节（最多 4 字节）作为锚点。
    size_t best_off = 0, best_len = 0;
    size_t i = 0;
    while (i < p.mask.size()) {
        if (!p.mask[i]) { ++i; continue; }
        size_t j = i;
        while (j < p.mask.size() && p.mask[j]) ++j;
        if (j - i > best_len) { best_len = j - i; best_off = i; }
        i = j;
    }
    if (best_len < 2) return false;
    if (best_len > 4) best_len = 4;
    anchor_off_ = best_off;

    uint32_t anchor = 0;
    for (size_t k = 0; k < best_len; ++k) {
        anchor = (anchor << 8) | p.bytes[anchor_off_ + k];
    }
    const uint32_t mask = best_len == 4 ? 0xFFFFFFFFu
                         : (best_len == 3 ? 0xFFFFFFu : 0xFFFFu);

    for (size_t off = 0; off + best_len <= len; ++off) {
        uint32_t v = 0;
        for (size_t k = 0; k < best_len; ++k) v = (v << 8) | start[off + k];
        if (v == anchor) map_[v & mask].push_back(static_cast<uint32_t>(off));
    }
    built_ = true;
    return true;
}

uintptr_t AnchorIndex::Find(size_t n) const {
    if (!built_ || !pat_.valid()) return 0;
    size_t anchor_len = 0;
    while (anchor_off_ + anchor_len < pat_.mask.size() && pat_.mask[anchor_off_ + anchor_len]) ++anchor_len;
    if (anchor_len > 4) anchor_len = 4;
    uint32_t anchor = 0;
    for (size_t k = 0; k < anchor_len; ++k) {
        anchor = (anchor << 8) | pat_.bytes[anchor_off_ + k];
    }
    auto it = map_.find(anchor);
    if (it == map_.end()) return 0;
    size_t seen = 0;
    const size_t plen = pat_.bytes.size();
    for (uint32_t off : it->second) {
        if (off < anchor_off_) continue;
        size_t base = off - anchor_off_;
        if (base + plen > len_) continue;
        if (MatchAt(start_, pat_, base)) {
            if (seen++ == n) return reinterpret_cast<uintptr_t>(start_ + base);
        }
    }
    return 0;
}

size_t AnchorIndex::candidates_scanned(size_t n) const {
    if (!built_ || !pat_.valid()) return 0;
    size_t anchor_len = 0;
    while (anchor_off_ + anchor_len < pat_.mask.size() && pat_.mask[anchor_off_ + anchor_len]) ++anchor_len;
    if (anchor_len > 4) anchor_len = 4;
    uint32_t anchor = 0;
    for (size_t k = 0; k < anchor_len; ++k) {
        anchor = (anchor << 8) | pat_.bytes[anchor_off_ + k];
    }
    auto it = map_.find(anchor);
    if (it == map_.end()) return 0;
    size_t seen = 0;
    const size_t plen = pat_.bytes.size();
    for (uint32_t off : it->second) {
        if (off < anchor_off_) continue;
        size_t base = off - anchor_off_;
        if (base + plen > len_) continue;
        if (MatchAt(start_, pat_, base)) {
            if (seen++ == n) return 1;  // 命中时至少扫了 1 个候选
        }
    }
    return 0;
}

}  // namespace lp
