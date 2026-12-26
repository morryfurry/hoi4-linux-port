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

        // --- 2026-12-27 候选锚点并入（/tmp/cand_out.txt 中 refs=1 且不在原表）---
        "Unit has no controller and not being transferred, this should be handled :", // rva=0x728710
        "pUnit->GetLocation() shouldn't be null", // rva=0x717e30
        "pMovingTo && \"How can we be moving but not have a province to move to?\"", // rva=0x72bc10
        "weird ai defense state assignment", // rva=0x7258b0
        "!pTemplate->Get().IsFromGovernmentInExile() && \"Untested code path.\"", // rva=0x7475f0
        "AI role '%s' is missing a specified role", // rva=0x7475f0
        "pState && \"What kind of building has no state?\"", // rva=0x752a70
        "pCheckProv && \"Province was null, investigate\"", // rva=0x74df00
        "!pTemplateOfExistingDivision->Get().IsFromGovernmentInExile() && \"Untested code path.\"", // rva=0x7479e0
        "pRole->GetAITemplateEntries().Contains( pBestTargetIncludingSuccessors )", // rva=0x7479e0
        "Unable to find a suitable province to deploy template. Country=", // rva=0x7502c0
        "_ProvinceId == ProvinceId && \"Province ID outside expected range\"", // rva=0x7526d0
        "XpType was neither ARMY, NAVY, or AIR", // rva=0x780c90
        "ChosenRole >= 0 && \"AI managed to choose to update a role with index below 0\"", // rva=0x7832f0
        "Failed to find enabled target template", // rva=0x783420
        "Expected non-empty air design weight array.", // rva=0x78c2f0
        "AI design equipment type has no category overlap with the role entry.", // rva=0x78eff0
        "Invasion front with no units", // rva=0x779be0
        "!\"Unit leader type not recognied\"", // rva=0x77e1c0
        "Encountered a division without a valid template reference.", // rva=0x78aab0
        "pTargetProvince && \"couldn't select target for operation\"", // rva=0x7c52a0
        "Mission set to BuildIntelNetwork but no state has been specified", // rva=0x7c6690
        "Unexpected operative state", // rva=0x7c18f0
        "vScore > 0_fixed && \"Choosing a focus that is not interesting for AI! Tell Henrik H.\"", // rva=0x7d2680
        "false && \"Orphaned AI general without military minister!\"", // rva=0x7e7440
        "AiVolunteerGeneral army in front was null", // rva=0x7e7600
        "AiVolunteerGeneral unit was null", // rva=0x7e7600
        "pUnit && pUnit->GetLocation()", // rva=0x7e7af0
        "Unit with null province in front AI!", // rva=0x7ef630
        "!ForceConcentrationUnits.IsEmpty() && \"Can this happen? In what situations? /BPM\"", // rva=0x7f1d70
        "We have a front section but the number of provinces is zero!", // rva=0x7f2860
        "FieldMarshalArmyCap > 0 && \"Assuming FieldMarshalArmyCap > 0 if NumWantedArmyGroups > 1\"", // rva=0x7f2860
        "AmountToPunction <= ReassignableUnitIdsOfArmy.GetSize()", // rva=0x7f5650
        "Front %s: reassigned %i units to army %i:", // rva=0x7fb070
        "Could not determine the theatre where to create the army group", // rva=0x7fba70
        "pPlan->IsArmyGroup() == false", // rva=0x7fda70
        "pPreviousProvince && \"pPreviousProvince is null, something wrong\"", // rva=0x8081e0
        "PreviousArmyId != NewArmyId", // rva=0x7f5650
        "FocusNavalEntry num national focuses %i", // rva=0x82b200
        "FocusNavalAirEntry size %i", // rva=0x82b200
        "FocusNavalAirEntry num national focuses %i", // rva=0x82b200
        "which doesn't match any plan in the AI strategy plan database.", // rva=0x841250
        "unexpected pp spending amounts for AI strategy", // rva=0x841250
        "Invalid ai weights token!", // rva=0x841fd0
        "nNextUsableIndex == nNumUsableNavalBases", // rva=0x82f2e0
        "Invalid division reference in country list of sent expedtionary forces.", // rva=0x830180
        "%s: Duplicate AI strategy plan id '%s'", // rva=0x857420
        "Using deprecated property 'match_to_count' in AI template. (at %s)", // rva=0x85fdc0
        "%s:%i AI template database entry '%s' is missing a specified role.", // rva=0x861700
        "Using deprecated property 'weight' in AI template. (at %s)", // rva=0x861cb0
        "Using deprecated property 'match_value' in AI template. (at %s)", // rva=0x861cb0
        "Using deprecated property 'stat_weights' in AI template. (at %s)", // rva=0x862e20
        "Using deprecated property 'target_width' in AI template. (at %s)", // rva=0x862e20
        "Using deprecated property 'width_weight' in AI template. (at %s)", // rva=0x862e20
        "Using deprecated property 'column_swap_factor' in AI template. (at %s)", // rva=0x862e20
        "Invalid value '%s' for 'division_names_group' in AI template. (at %s)", // rva=0x862e20
        "Invalid subunit scripted in AI template. (at %s)", // rva=0x863780
        "pTargetProv == Target._pProvince && \"These should be same, right?\"", // rva=0x865680
        "AttackWidthNrProvinces > 0", // rva=0x866bb0
        "pNextTargetTemplate->GetToken() == ReplaceWithToken", // rva=0x8779d0
        "A scripted template has invalid/non-enabled parent AI: %s", // rva=0x877f20
        "has no default HQ template. Fallback to first available", // rva=0x8822a0
        "Could not find any follow province", // rva=0x882a80
        "Couldn't find an adequate prison province", // rva=0x8839c0
        "Attempting to put a port on a landlocked province!", // rva=0x885570
        "no supply node building template defined", // rva=0x889dc0
        "no rail way building template defined", // rva=0x889dc0
        "no infrastructure building template defined", // rva=0x889dc0
        "no naval base building template defined", // rva=0x889dc0
        "no arms factory building template defined", // rva=0x889dc0
        "no industrial complex building template defined", // rva=0x889dc0
        "IsProvince() && \"Trying to get a province building level on state building status\"", // rva=0x89b340
        "Missing localization key for state category: %s", // rva=0x89b340
        "%s:%i %s is not state modifier!", // rva=0x8a9760
        "%s:%i Invalid building template group!", // rva=0x8ada00
        "%s:%i State limit should be positive number!", // rva=0x8ada00
        "%s:%i Province limit should be positive number!", // rva=0x8ada00
        "%s:%i Province limit should be smaller or equal to state limit!", // rva=0x8ada00
        "%s:%i %s is not country modifier!", // rva=0x8ae7f0
        "has not generated cost modifier.", // rva=0x8dc570
        "IndexToUse >= 0 && IndexToUse < SkillModifiers.GetSize()", // rva=0x8f3200
        ": region list contains invalid entries (max id =", // rva=0x908af0
        "Failed to find faction template: %s", // rva=0x909f50
        "' on a faction without a template", // rva=0x90eff0
        "' while creating a faction from template '", // rva=0x9fbae0
        "#~ does not own the theater", // rva=0xa09140
        "There is no localization for the autonomous state name: %s", // rva=0xa37ff0
        "pArmy && \"Expeditionary army ref no longer valid\"", // rva=0xa4fcb0
        "#~ proposed diplomatic action carries state from an earlier execution", // rva=0xa70080
        ": trigger is false for:", // rva=0xa7ed30
        "Why are we being asked to give state control to country I am not fighting with in a war?", // rva=0xab5b00
        "Why are we trying to give state control to country I am not fighting with in a war?", // rva=0xab8180
        "Invalid AI decision when processing incoming diplomatic action!", // rva=0xacbea0
        "!_RelationsWithModifier.Contains( pNewRelation ) && \"Already added\"", // rva=0xaec220
        "!_RelationsWithModifierOnUs.Contains( pNewRelation ) && \"Already added\"", // rva=0xaec360
        "Volunteers transfer - Armies should belong to some theatre at this point!", // rva=0xaf81a0
        "Volunteers transfer - There is an army in the wrong theatre!", // rva=0xaf81a0
        "Could not get track template", // rva=0xb23cc0
        "unlock_subunit: Invalid subunit %s", // rva=0xb30170
        "Invalid doctrine token in has_doctrine trigger: %s", // rva=0xb30750
        "Invalid track token in has_doctrine trigger: %s", // rva=0xb30e90
        "Invalid track token in has_subdoctrine_in_track trigger: %s", // rva=0xb312b0
        "Invalid or missing track in mastery trigger", // rva=0xb31a30
        "Invalid or missing subdoctrine in mastery trigger", // rva=0xb32280
        "Unknown tactic in has_tactic trigger: %s", // rva=0xb327d0
        "Invalid folder token in has_any_grand_doctrine trigger: %s", // rva=0xb32a40
        "add_building_construction: indicated province", // rva=0xb3d780
        "Invalid province for add_building_construction:", // rva=0xb3d780
        "Adds planning skill to a unit leader", // rva=0x51be50
        "Adds a skill level to a unit leader", // rva=0x51be50
        "remove exile tag from scope unit leader. remove_exile_tag = yes", // rva=0x51be50
        "changes the name of unit leader. no tooltip is generated", // rva=0x51be50
        "changes the portrait of unit leader. no tooltip is generated", // rva=0x51be50
        "changes the description of unit leader. no tooltip is generated", // rva=0x51be50
        "remove a unit leader ( remove_unit_leader=ID )", // rva=0x51be50
        "Add trait to unit leader.", // rva=0x51be50
        "add a timed trait to unit leader", // rva=0x51be50
        "add trait to unit leader", // rva=0x51be50
        "Remove trait from unit leader", // rva=0x51be50
        "Grant experience to the scoped in unit leader. Cannot be used to remove experience.", // rva=0x51be50
        "Boost planning of units that are belongs to the army group/navy of this unit leader", // rva=0x51be50
        "modify unit leader flag. Only modifies if flag already exists.", // rva=0x51be50
        "Adds defense skill to a unit leader", // rva=0x51be50
        "Adds logistics skill to a unit leader", // rva=0x51be50
        "Give [hours] of supply to units being controlled by this leader.", // rva=0x51be50
        "Fires a unit leader event for owner country.", // rva=0x51be50
        "The effect scope is not a unit leader!", // rva=0xb460b0
        "%s: Failed to deduce the unit leader from scope", // rva=0xb45f90
        "Scope does not have a UnitLeader", // rva=0xb48410
        "%s: Could not find the country owning the unit leader", // rva=0xb4b4c0
        "Unit leader controls no armies", // rva=0xb4d060
        "Failed to access Army Leader in captured_by effect", // rva=0xb584d0
        "Failed to access Army Leader in release_from_captivity effect", // rva=0xb59260
        "pState != nullptr && \"Effect checking state owner needs a scope with state assigned.\"", // rva=0xb5cf90
        "Unsupported target in state_event: trigger_for = %s", // rva=0xb65380
        "*Tried to trigger non-existant event:", // rva=0xb65690
        "Wrong target in state_event: trigger_for = %s", // rva=0xb65f00
        "Invalid random state for effect", // rva=0xb6b7b0
        "launch nuke at a state. usage :", // rva=0x51ce40
        "Add opinion modifier(s) to target(s)", // rva=0x51ce40
        "Remove opinion modifier from target", // rva=0x51ce40
        "add a division template to country", // rva=0x51ce40
        "Add units to division template for a country. Example:", // rva=0x51ce40
        "set owner and controller for state", // rva=0x51ce40
        "set controller for state", // rva=0x51ce40
        "set controller for province", // rva=0x51ce40
        "Executes children effects on a random operatives that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "%s: Unable to create unit leader with id %i", // rva=0xb82000
        "Add naval commander to character", // rva=0x51ce40
        "Remove unit leader role to character", // rva=0x51ce40
        "![MD] Transfer units (air, army, navy) to another country.", // rva=0x51ce40
        "Executes children effects on a random state that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random neighbor state that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random owned state that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random controlled state that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random core state that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random neighbor country that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random enemy country that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Executes children effects on random occupied country that fulfills the \"limit\" trigger.", // rva=0x51ce40
        "Adds manpower to the country in scope or locally on a state if in state scope", // rva=0x51ce40
        "releases specified country as a puppet using your owned states", // rva=0x51ce40
        "releases specified country as a puppet using your owned or controlled states", // rva=0x51ce40
        "releases specified country as puppet using states you own or control", // rva=0x51ce40
        "add army experience for country", // rva=0x51ce40
        "add naval experience for country", // rva=0x51ce40
        "add air experience for country", // rva=0x51ce40
        "Adds/removes resource production to state", // rva=0x51ce40
        "Creates trade between two countries", // rva=0x51ce40
        "Goes to stated province.", // rva=0x51ce40
        "Adds strategy entry to country AI", // rva=0x51ce40
        "Create unit effect, just like in OOB, example:", // rva=0x51ce40
        "delete units of a country. no tooltip is generated. example:", // rva=0x51ce40
        "set_province_name = { id = <province id> name = <string> } - Set name for a province", // rva=0x51ce40
        "reset name of a province back to localization one.", // rva=0x51ce40
        "Adds a static modifier between current scope and target", // rva=0x51ce40
        "Removes a static modifier between current scope and target", // rva=0x51ce40
        "Invalid Decision ID for unlock_decision_tooltip", // rva=0xb8b160
        "Invalid Decision ID for activate_mission_tooltip", // rva=0xb8b830
        "Invalid Decision Category %s", // rva=0xb8bdc0
        "Invalid Decision ID for activate decision effect", // rva=0xb8c0e0
        "Activates specified decision for scope country", // rva=0x51ce40
        "Invalid Decision ID for activate_mission", // rva=0xb8cec0
        "Invalid Decision ID for targeted decision effect", // rva=0xb8d830
        "Removes targeted decisions or mission.", // rva=0x51ce40
        "Invalid Decision ID for add_days_remove", // rva=0xb8ed10
        "adds/removes days to 'days_remove' value of a decision", // rva=0x51ce40
        "Invalid Decision ID for add_days_mission_timeout", // rva=0xb8f340
        "add efficiency factor to strategic region for from country", // rva=0x51ce40
        "Removes decision on cooldown to reactivate or remove.", // rva=0x51ce40
        "Runs the effect as long as a trigger is true", // rva=0x51ce40
        "Invalid states for start_border_war", // rva=0xb8ff20
        "States are controlled by same county", // rva=0xb8ff20
        "States are controlled by an enemy for start_border_war", // rva=0xb8ff20
        "States are controlled by an friend for start_border_war", // rva=0xb8ff20
        "States are not neighbor for start_border_war", // rva=0xb8ff20
        "trying to add a non border province for start_border_war", // rva=0xb8ff20
        "start_border_war: no units available for attacker state %d", // rva=0xb924a0
        "start_border_war: no units available for defender state %d", // rva=0xb924a0
        "Invalid result for handling no units for one of the sides in a border war.", // rva=0xb924a0
        "start a border war between two states. Example:", // rva=0x51ce40
        "finalizes border war between two states, wins or cancels it", // rva=0x51ce40
        "cancel border war between two states", // rva=0x51ce40
        "Set lock status for a division template", // rva=0x51ce40
        "Set division cap for a division template", // rva=0x51ce40
        "Clears division cap for a division template", // rva=0x51ce40
        "Force allows division recruiting for a division template", // rva=0x51ce40
        "Delete a template and its units", // rva=0x51ce40
        "Add mines to a strategic region for scoped country.", // rva=0x51ce40
        "\"Gives rights to take resources from specified state.", // rva=0x51ce40
        "Remove resource right to state for scope country. remove_resource_rights = ID", // rva=0x51ce40
        "The unit leader deduced is not an operative.", // rva=0xb9a780
        "Harm an operative. The specified value is subject to modifiers.", // rva=0x51ce40
        "deletes units that uses a specific template :", // rva=0x51ce40
        "%s scoped country does not have naval base", // rva=0xb9cc70
        "create a ship from another country and assign it to the reserve fleet.", // rva=0x51ce40
        "Builds/adds railway level between two provinces or along a path. Example:", // rva=0x51ce40
        "sets victory points for a province", // rva=0x51ce40
        "adds victory point to province", // rva=0x51ce40
        "damages units for given conditions. no tooltip generated", // rva=0x51ce40
        "\"Adds permanent subunit and subunit category bonuses for country.", // rva=0x51ce40
        "%s Not allowed to add battalion (%s) to template %s", // rva=0xbbd580
        "%s did not find template for %s in add_units_to_division_template", // rva=0xbbd580
        "%s invalid state in transfer_state", // rva=0xbbe530
        "%s: attempted to transfer units between the two same countries", // rva=0xbda590
        "_set_autonomy_: could not find the autonomy state", // rva=0xbeae30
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
