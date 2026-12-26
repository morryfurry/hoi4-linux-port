// anchor_scan.cpp
#include "anchor_scan.h"

#include <elf.h>

#include <algorithm>
#include <cstring>
#include <unordered_map>

namespace lp {

namespace {

bool PrologueAt(const uint8_t* p) {
    // push rbp; mov rbp, rsp
    if (p[0] == 0x55 && p[1] == 0x48 && p[2] == 0x89 && p[3] == 0xE5) return true;
    // endbr64
    if (p[0] == 0xF3 && p[1] == 0x0F && p[2] == 0x1E && p[3] == 0xFA) return true;
    // push r15 / r14 / r13 / r12 / rbx
    if (p[0] == 0x41 && (p[1] == 0x57 || p[1] == 0x56 || p[1] == 0x55 || p[1] == 0x54)) return true;
    if (p[0] == 0x53) return true;
    // sub rsp, imm (frame alloc without saved regs)
    if (p[0] == 0x48 && p[1] == 0x83 && p[2] == 0xEC) return true;
    if (p[0] == 0x48 && p[1] == 0x81 && p[2] == 0xEC) return true;
    // mov [rsp+x], rbx 等
    if (p[0] == 0x48 && p[1] == 0x89 && p[2] == 0x5C && p[3] == 0x24) return true;
    return false;
}

bool IsPadByte(uint8_t b) {
    return b == 0xCC || b == 0x90 || b == 0xC3 || b == 0x00;
}

// RIP 相对 LEA 全量索引：target → [xref...]，一次扫描 .text，供所有锚点复用。
using LeaMap = std::unordered_map<uintptr_t, std::vector<uintptr_t>>;

void BuildLeaIndex(const ModuleView& m, LeaMap& out) {
    out.clear();
    if (!m.valid()) return;
    const uint8_t* t = m.text;
    const uintptr_t tbase = reinterpret_cast<uintptr_t>(t);
    // memchr 找 0x8D 再回看 rex 字节：SIMD 化，比逐字节判定快数倍。
    const size_t n = m.text_size;
    size_t pos = 0;
    while (pos + 8 <= n) {
        const uint8_t* q = static_cast<const uint8_t*>(
            std::memchr(t + pos, 0x8D, n - pos - 7));
        if (!q) break;
        const size_t j = static_cast<size_t>(q - t);
        pos = j + 1;
        if (j < 1) continue;
        const uint8_t rex = t[j - 1];
        if (rex != 0x48 && rex != 0x4C) continue;
        if ((t[j + 1] & 0xC7) != 0x05) continue;
        int32_t disp = 0;
        std::memcpy(&disp, t + j + 2, 4);
        const uintptr_t nxt = tbase + j + 6;
        const uintptr_t tgt = static_cast<uintptr_t>(static_cast<int64_t>(nxt) + disp);
        out[tgt].push_back(tbase + (j - 1));
    }
}

const LeaMap& CachedLeaIndex(const ModuleView& m, const void* key) {
    static thread_local const void* last_key = nullptr;
    static thread_local uintptr_t last_text = 0;
    static thread_local size_t last_size = 0;
    static thread_local LeaMap map;
    if (last_key != key || last_text != reinterpret_cast<uintptr_t>(m.text) ||
        last_size != m.text_size) {
        BuildLeaIndex(m, map);
        last_key = key;
        last_text = reinterpret_cast<uintptr_t>(m.text);
        last_size = m.text_size;
    }
    return map;
}

}  // namespace

uintptr_t FindAnchorString(const ModuleView& m, const char* anchor) {
    if (!anchor || !anchor[0]) return 0;
    const size_t len = std::strlen(anchor);
    const uint8_t* needle = reinterpret_cast<const uint8_t*>(anchor);
    uintptr_t found = 0;
    auto scan = [&](uintptr_t lo, size_t total) -> bool {
        if (!lo || total < len) return true;
        const uint8_t* cur = reinterpret_cast<const uint8_t*>(lo);
        size_t remaining = total;
        while (remaining >= len) {
            const uint8_t* end = cur + remaining;
            const uint8_t* p = std::search(cur, end, needle, needle + len);
            if (p == end) return true;
            if (found) return false;  // 第二次命中 → 不唯一
            found = reinterpret_cast<uintptr_t>(p);
            const size_t adv = static_cast<size_t>(p - cur) + len;
            remaining -= adv;
            cur = p + len;
        }
        return true;
    };
    if (!m.segs.empty()) {
        for (const Segment& s : m.segs) {
            if (!(s.flags & PF_R)) continue;
            if (!scan(s.addr, s.size)) return 0;
        }
    } else {
        if (!scan(m.image_lo, static_cast<size_t>(m.image_hi - m.image_lo))) return 0;
    }
    return found;
}

std::vector<uintptr_t> FindAnchorStrings(const ModuleView& m,
                                         const std::vector<const char*>& names) {
    std::vector<uintptr_t> out(names.size(), 0);
    struct Node { uint16_t idx; int32_t next; };
    std::vector<int32_t> head(65536, -1);
    std::vector<Node> nodes;
    std::vector<size_t> lens(names.size(), 0);
    for (size_t i = 0; i < names.size(); ++i) {
        if (!names[i] || !names[i][0]) continue;
        lens[i] = std::strlen(names[i]);
        if (lens[i] < 2) continue;
        const uint16_t key = static_cast<uint16_t>(
            (static_cast<uint16_t>(static_cast<uint8_t>(names[i][0])) << 8) |
            static_cast<uint8_t>(names[i][1]));
        nodes.push_back(Node{static_cast<uint16_t>(i), head[key]});
        head[key] = static_cast<int32_t>(nodes.size() - 1);
    }
    std::vector<uint8_t> state(names.size(), 0);  // 0 未命中 1 已命中 2 多次

    auto scanRegion = [&](uintptr_t lo, size_t total) {
        if (!lo || total < 2) return;
        const uint8_t* p = reinterpret_cast<const uint8_t*>(lo);
        for (size_t i = 0; i + 2 <= total; ++i) {
            const uint16_t key = static_cast<uint16_t>(
                (static_cast<uint16_t>(p[i]) << 8) | p[i + 1]);
            int32_t n = head[key];
            if (n < 0) continue;
            for (; n >= 0; n = nodes[n].next) {
                const size_t idx = nodes[n].idx;
                const size_t len = lens[idx];
                if (i + len > total) continue;
                if (std::memcmp(p + i, names[idx], len) == 0) {
                    if (state[idx] == 0) {
                        out[idx] = lo + i;
                        state[idx] = 1;
                    } else if (state[idx] == 1) {
                        state[idx] = 2;
                        out[idx] = 0;
                    }
                }
            }
        }
    };

    if (!m.segs.empty()) {
        for (const Segment& s : m.segs) {
            if (!(s.flags & PF_R)) continue;
            scanRegion(s.addr, s.size);
        }
    } else if (m.image_lo && m.image_hi > m.image_lo) {
        scanRegion(m.image_lo, static_cast<size_t>(m.image_hi - m.image_lo));
    }
    return out;
}

size_t CollectAnchorRefs(const ModuleView& m, uintptr_t str_addr,
                         std::vector<uintptr_t>& out) {
    out.clear();
    if (!m.valid() || !str_addr) return 0;
    const LeaMap& idx = CachedLeaIndex(m, m.text);
    auto it = idx.find(str_addr);
    if (it == idx.end()) return 0;
    out = it->second;
    return out.size();
}

uintptr_t FindFunctionStart(const ModuleView& m, uintptr_t xref, size_t window) {
    if (!m.valid() || xref < reinterpret_cast<uintptr_t>(m.text)) return 0;
    const uintptr_t tbase = reinterpret_cast<uintptr_t>(m.text);
    const uintptr_t tend = tbase + m.text_size;
    if (xref >= tend) return 0;
    uintptr_t lo = xref > window ? xref - window : tbase;
    if (lo < tbase) lo = tbase;
    uintptr_t cand = (xref - 1) & ~static_cast<uintptr_t>(0xF);
    for (; cand >= lo; cand -= 16) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(cand);
        if (!PrologueAt(p)) continue;
        if (cand > tbase) {
            const uint8_t prev = reinterpret_cast<const uint8_t*>(cand)[-1];
            if (!IsPadByte(prev)) {
                bool pad = true;
                for (uintptr_t q = cand - 16; q < cand; ++q) {
                    if (!IsPadByte(*reinterpret_cast<const uint8_t*>(q))) { pad = false; break; }
                }
                if (!pad) continue;
            }
        }
        return cand;
    }
    return 0;
}

AnchorResult ResolveAnchor(const ModuleView& m, const std::string& anchor) {
    AnchorResult r;
    r.name = anchor;
    r.str_addr = FindAnchorString(m, anchor.c_str());
    if (!r.str_addr) return r;
    std::vector<uintptr_t> refs;
    r.refs = CollectAnchorRefs(m, r.str_addr, refs);
    if (r.refs != 1) return r;
    r.xref = refs[0];
    r.func = FindFunctionStart(m, r.xref);
    if (r.func && m.base) r.func_rva = static_cast<uint64_t>(r.func - m.base);
    return r;
}

const std::vector<const char*>& AnchorNames() {
    static const std::vector<const char*> kAnchors = {
        "country.calc_modifier",
        "countryHourlyUpdateOnlyChangeSafePrivateAndCache",
        "adjacency.tick",
        "Decision.UpdateTargetedDecisions",
        "country.daily_parallel",
        "Hourly tick on ",
        "Naval base province without sea province",
        "!_NonLocalNodes.Contains( NodeProvince )",
        "Unknown node type",
        "scripted_gui.window",
        "theatremanager.endbundle",
        "PEACE_TREATY_THREAT",
        "RESOURCES_ADDITIONAL_TOOLTIP",
        " NewController:",
        "Specified path was invalid, fallback not enabled",
        "Packet of ",
        "Chunk Received [",
        "CSendChunk Execute: chunk ",
        "Sending blob size ",
        "Sending chunk ",
        "Couldn't find texture file: '",
        "trying to delete the same 2d object twice",
        " was not found in country scope ",
        "an on action is called during deletion",
        "_Priority_AboveNormal",
        "Cannot create more than max number of task threads",
        "incorrect header check",
        // --- #1-#8 方向新增（2026-12-27 探测：全部 refs=1 唯一解析）---
        "ai lacks capital and still tries to solve supply",
        "AirSupplyRequested >= 0_fixed && \"Region Capacities setup incorrectly\"",
        "AirGroupList.IsEmpty() && \"Trying to delete an air group from a theatre it does not belong to\"",
        "AirTheatreList.IsEmpty() && \"Trying to remove air theatres from a country the theatre does not belong to\"",
        "AirTheatre != _AirTheatre && \"The target air theatre was found in the source list. Will cause inf loop.\"",
        "AirGroup.IsValid() && \"Can not select an invalid air group\"",
        "AirWingToTransfer && \"AirWingToTransfer should not be null\"",
        "AirWing.GetCountryTag() != pTransfer->GetOwnerTag() && \"We are attacking our own convoys!\"",
        "AllowedMissions.GetSize() <= 1 && \"You can only have one mission type for a taskforce template\"",
        "BattalionCount._pSubunit && \"Sub unit definition is null, this will probably crash now\"",
        "Army refers to a non existing division template",
        "AvailableFactories >= 0 && \"math fuckup, shouldn't be negative\"",
        "Assigned && \"Failed to assign the operative to counter intelligence after its release\"",
        "Building template %s has a hard max level of %d, but terrain type %s has a max level of %d",
        "Building.GetCurrentLevel() > nOldLevel && \"Unsupported building level destruction.\"",
        "AiDesire._pAction->Equals( *pAction ) && \"Should be clones\"",
        "false && \"A scripted trigger uses the same name as a coded trigger.\"",
        "pState != nullptr && \"Trigger checking state controller needs a scope with state assigned.\"",
        "0 == pRef && \"this might cause ctd\"",
    };
    return kAnchors;
}

std::vector<AnchorResult> ResolveAllAnchors(const ModuleView& m) {
    const auto& names = AnchorNames();
    std::vector<AnchorResult> out;
    out.reserve(names.size());
    const std::vector<uintptr_t> strs = FindAnchorStrings(m, names);
    for (size_t i = 0; i < names.size(); ++i) {
        AnchorResult r;
        r.name = names[i];
        r.str_addr = strs[i];
        if (r.str_addr) {
            std::vector<uintptr_t> refs;
            r.refs = CollectAnchorRefs(m, r.str_addr, refs);
            if (r.refs == 1) {
                r.xref = refs[0];
                r.func = FindFunctionStart(m, r.xref);
                if (r.func && m.base) r.func_rva = static_cast<uint64_t>(r.func - m.base);
            }
        }
        out.push_back(std::move(r));
    }
    return out;
}

}  // namespace lp
