// anchor_cache.cpp
#include "anchor_cache.h"

#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

#include "proc_guard.h"

namespace lp {
namespace {

std::string g_cache_path;

std::string BuildKey(const ModuleView& m) {
    if (!m.build_id.empty()) return "bid:" + m.build_id;
    std::ostringstream os;
    const uintptr_t text_rva =
        m.base && m.text ? reinterpret_cast<uintptr_t>(m.text) - m.base : 0;
    os << "sig:" << std::hex << m.text_size << ":" << text_rva;
    return os.str();
}

std::string HexBytes(const uint8_t* p, size_t n) {
    static const char* k = "0123456789abcdef";
    std::string s;
    s.resize(n * 2);
    for (size_t i = 0; i < n; ++i) {
        s[i * 2] = k[p[i] >> 4];
        s[i * 2 + 1] = k[p[i] & 0xF];
    }
    return s;
}

bool ParseHex(const std::string& s, std::vector<uint8_t>& out) {
    if (s.size() % 2 != 0) return false;
    out.clear();
    for (size_t i = 0; i < s.size(); i += 2) {
        auto v = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        const int hi = v(s[i]), lo = v(s[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return true;
}

void MakeParentDirs(const std::string& path) {
    const size_t pos = path.find_last_of('/');
    if (pos == std::string::npos || pos == 0) return;
    const std::string dir = path.substr(0, pos);
    std::string cur;
    for (size_t i = 0; i < dir.size(); ++i) {
        cur.push_back(dir[i]);
        if (dir[i] == '/' && cur.size() > 1) ::mkdir(cur.c_str(), 0755);
    }
    ::mkdir(dir.c_str(), 0755);
}

bool FingerprintOk(const ModuleView& m, uint64_t func_rva, const std::vector<uint8_t>& fp) {
    if (!m.valid() || fp.empty()) return false;
    const uintptr_t addr = m.base + func_rva;
    const uintptr_t tbase = reinterpret_cast<uintptr_t>(m.text);
    if (addr < tbase || addr + fp.size() > tbase + m.text_size) return false;
    return std::memcmp(reinterpret_cast<const void*>(addr), fp.data(), fp.size()) == 0;
}

}  // namespace

std::string AnchorCacheDefaultPath() {
    if (const char* e = std::getenv("HOI4PA_ANCHOR_CACHE"); e && *e) return e;
    if (const char* x = std::getenv("XDG_CACHE_HOME"); x && *x)
        return std::string(x) + "/hoi4pa/anchor_cache.tsv";
    if (const char* h = std::getenv("HOME"); h && *h)
        return std::string(h) + "/.cache/hoi4pa/anchor_cache.tsv";
    return "/tmp/hoi4pa_anchor_cache.tsv";
}

void SetAnchorCachePath(const std::string& path) { g_cache_path = path; }

std::string AnchorCachePath() {
    return g_cache_path.empty() ? AnchorCacheDefaultPath() : g_cache_path;
}

std::vector<AnchorResult> LoadAnchorCache(const ModuleView& m, const std::string& path,
                                          size_t* total_entries) {
    std::vector<AnchorResult> out;
    if (total_entries) *total_entries = 0;
    std::ifstream in(path);
    if (!in) return out;
    const std::string key = BuildKey(m);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (total_entries) ++(*total_entries);
        // key \t name \t str_rva \t xref_rva \t func_rva \t fp_hex
        std::vector<std::string> cols;
        {
            std::stringstream ss(line);
            std::string c;
            while (std::getline(ss, c, '\t')) cols.push_back(c);
        }
        if (cols.size() != 6) continue;
        if (cols[0] != key) continue;
        std::vector<uint8_t> fp;
        if (!ParseHex(cols[5], fp) || fp.size() < 4) continue;
        AnchorResult r;
        r.name = cols[1];
        r.str_addr = static_cast<uintptr_t>(std::strtoull(cols[2].c_str(), nullptr, 16));
        r.xref = static_cast<uintptr_t>(std::strtoull(cols[3].c_str(), nullptr, 16));
        const uint64_t func_rva = std::strtoull(cols[4].c_str(), nullptr, 16);
        if (!FingerprintOk(m, func_rva, fp)) continue;
        r.func_rva = func_rva;
        r.func = m.base + func_rva;
        r.refs = 1;
        out.push_back(std::move(r));
    }
    return out;
}

bool SaveAnchorCache(const ModuleView& m, const std::vector<AnchorResult>& anchors,
                     const std::string& path) {
    if (!m.valid() || path.empty()) return false;
    MakeParentDirs(path);
    const std::string key = BuildKey(m);
    std::map<std::string, const AnchorResult*> by_name;
    for (const AnchorResult& a : anchors) by_name[a.name] = &a;

    // 保留其它 build_id 的旧行，覆盖当前 build_id 的行。
    std::vector<std::string> other_lines;
    {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            const size_t tab = line.find('\t');
            if (tab != std::string::npos && line.substr(0, tab) == key) continue;
            other_lines.push_back(line);
        }
    }

    const std::string tmp = path + ".tmp." + std::to_string(::getpid());
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) return false;
        out << "# hoi4pa anchor cache v1\n";
        for (const std::string& l : other_lines) out << l << "\n";
        for (const auto& kv : by_name) {
            const AnchorResult& a = *kv.second;
            const uintptr_t func = a.func;
            if (!func || a.refs != 1) continue;
            const uintptr_t tbase = reinterpret_cast<uintptr_t>(m.text);
            const size_t fp_len = 8;
            if (func < tbase || func + fp_len > tbase + m.text_size) continue;
            const std::string fp = HexBytes(reinterpret_cast<const uint8_t*>(func), fp_len);
            out << key << "\t" << a.name << "\t" << std::hex
                << (a.str_addr >= m.base ? a.str_addr - m.base : a.str_addr) << "\t"
                << (a.xref >= m.base ? a.xref - m.base : a.xref)
                << "\t" << a.func_rva << "\t" << fp << std::dec << "\n";
        }
        if (!out) return false;
    }
    if (::rename(tmp.c_str(), path.c_str()) != 0) {
        ::unlink(tmp.c_str());
        return false;
    }
    return true;
}

std::vector<AnchorResult> ResolveAllAnchorsCached(const ModuleView& m) {
    const std::string path = AnchorCachePath();
    std::vector<AnchorResult> cached = LoadAnchorCache(m, path);
    std::map<std::string, AnchorResult> hits;
    for (AnchorResult& a : cached) hits[a.name] = std::move(a);

    const auto& names = AnchorNames();
    std::vector<AnchorResult> out(names.size());
    std::vector<const char*> missing_names;
    std::vector<size_t> missing_idx;
    size_t cache_hits = 0;
    for (size_t i = 0; i < names.size(); ++i) {
        auto it = hits.find(names[i]);
        if (it != hits.end()) {
            out[i] = it->second;
            out[i].str_addr = m.base + out[i].str_addr;  // 缓存存的是 RVA
            out[i].xref = m.base + out[i].xref;
            ++cache_hits;
            continue;
        }
        missing_names.push_back(names[i]);
        missing_idx.push_back(i);
    }
    if (!missing_names.empty()) {
        // 一次单趟扫描定位全部缺失锚点字符串，再各自反查 xref/函数入口。
        const std::vector<uintptr_t> strs = FindAnchorStrings(m, missing_names);
        for (size_t k = 0; k < missing_names.size(); ++k) {
            AnchorResult r;
            r.name = missing_names[k];
            r.str_addr = strs[k];
            if (r.str_addr) {
                std::vector<uintptr_t> refs;
                r.refs = CollectAnchorRefs(m, r.str_addr, refs);
                if (r.refs == 1) {
                    r.xref = refs[0];
                    r.func = FindFunctionStart(m, r.xref);
                    if (r.func && m.base) r.func_rva = static_cast<uint64_t>(r.func - m.base);
                }
            }
            out[missing_idx[k]] = std::move(r);
        }
    }
    LogLine("[anchor-cache] path=%s hits=%zu/%zu", path.c_str(), cache_hits, names.size());
    if (cache_hits < names.size()) SaveAnchorCache(m, out, path);
    return out;
}

}  // namespace lp
