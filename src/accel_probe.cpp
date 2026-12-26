// accel_probe.cpp
#include "accel_probe.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <set>
#include <thread>

#include "demo_count.h"
#include "port_hooks.h"
#include "proc_guard.h"

namespace lp {
namespace {

struct Slot {
    std::string name;
    uint64_t    counter = 0;
    void*       stub = nullptr;
};

std::mutex g_mu;
std::set<uintptr_t>& HookTargets() {
    static auto* v = new std::set<uintptr_t>();
    return *v;
}
std::deque<Slot*>& Slots() {
    static auto* v = new std::deque<Slot*>();
    return *v;
}

Slot* FindByStubLocked(void* stub) {
    for (Slot* s : Slots()) {
        if (s->stub == stub) return s;
    }
    return nullptr;
}

void RegisterSlot(Slot* s) {
    std::lock_guard<std::mutex> lk(g_mu);
    Slots().push_back(s);
}

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

}  // namespace

std::vector<std::string> ProbeSelectAnchors(const std::string& csv) {
    std::vector<std::string> out;
    const std::string v = Trim(csv);
    if (v.empty()) return out;
    if (v == "all") {
        for (const char* a : AnchorNames()) out.emplace_back(a);
        return out;
    }
    std::set<std::string> seen;
    size_t pos = 0;
    while (pos <= v.size()) {
        size_t comma = v.find(',', pos);
        if (comma == std::string::npos) comma = v.size();
        const std::string name = Trim(v.substr(pos, comma - pos));
        if (!name.empty() && seen.insert(name).second) out.push_back(name);
        pos = comma + 1;
        if (comma == v.size()) break;
    }
    return out;
}

bool ProbeInstallFunction(const std::string& name, void* target, Hook& out,
                          const char** err) {
    if (!target) return false;
    Slot* s = new Slot();
    s->name = name;
    s->stub = MakeCountDetour(&s->counter);
    if (!s->stub) {
        delete s;
        if (err) *err = "MakeCountDetour failed";
        return false;
    }
    if (!InstallHook(target, s->stub, out, err)) {
        delete s;
        return false;
    }
    BindCountDetour(s->stub, reinterpret_cast<void*>(out.tramp));
    RegisterSlot(s);
    return true;
}

void ProbeRegisterAnchors(const std::vector<AnchorResult>& anchors,
                          const std::vector<std::string>& names) {
    if (names.empty()) return;
    for (const std::string& name : names) {
        const AnchorResult* found = nullptr;
        for (const AnchorResult& a : anchors) {
            if (a.name == name) { found = &a; break; }
        }
        if (!found) {
            LogLine("[probe] %s : anchor not in list", name.c_str());
            continue;
        }
        if (!found->func || found->refs != 1) {
            LogLine("[probe] %s : unresolved (refs=%zu)", name.c_str(), found->refs);
            continue;
        }
        {
            std::lock_guard<std::mutex> lk(g_mu);
            bool dup = false;
            for (Slot* ex : Slots()) {
                if (ex->name == name) { dup = true; break; }
            }
            if (dup) {
                LogLine("[probe] %s : already registered, skip", name.c_str());
                continue;
            }
            // 同一地址只允许装一个探针钩子；否则第二枚会覆盖首枚的 5 字节跳板。
            if (HookTargets().count(static_cast<uintptr_t>(found->func)) != 0) {
                LogLine("[probe] %s : target 0x%llx already probed, skip", name.c_str(),
                        static_cast<unsigned long long>(found->func));
                continue;
            }
            HookTargets().insert(static_cast<uintptr_t>(found->func));
        }
        Slot* s = new Slot();
        s->name = name;
        s->stub = MakeCountDetour(&s->counter);
        if (!s->stub) {
            delete s;
            LogLine("[probe] %s : MakeCountDetour failed", name.c_str());
            continue;
        }
        HookSpec spec;
        spec.name = "probe:" + name;
        spec.anchor = name;
        spec.detour = s->stub;
        HookSpecs().push_back(spec);
        RegisterSlot(s);
    }
}

void ProbeBindInstalled(const std::vector<Hook>& installed) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (const Hook& h : installed) {
        if (!h.detour) continue;
        Slot* s = FindByStubLocked(h.detour);
        if (!s) continue;
        BindCountDetour(s->stub, reinterpret_cast<void*>(h.tramp));
        LogLine("[probe] %s : bound target=0x%llx tramp=0x%llx", s->name.c_str(),
                static_cast<unsigned long long>(h.target),
                static_cast<unsigned long long>(h.tramp));
    }
}

uint64_t ProbeCount(const std::string& name) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (Slot* s : Slots()) {
        if (s->name == name) return __atomic_load_n(&s->counter, __ATOMIC_RELAXED);
    }
    return 0;
}

void ProbeDump() {
    std::lock_guard<std::mutex> lk(g_mu);
    for (Slot* s : Slots()) {
        LogLine("[probe] calls=%-10llu %s",
                static_cast<unsigned long long>(__atomic_load_n(&s->counter, __ATOMIC_RELAXED)),
                s->name.c_str());
    }
}

void ProbeStartDumpThread(int interval_sec) {
    if (interval_sec <= 0) return;
    std::thread([interval_sec] {
        for (;;) {
            std::this_thread::sleep_for(std::chrono::seconds(interval_sec));
            ProbeDump();
        }
    }).detach();
    LogLine("[probe] dump thread every %ds", interval_sec);
}

}  // namespace lp
