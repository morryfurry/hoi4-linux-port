// port_hooks.cpp
#include "port_hooks.h"

#include <cstdio>

#include "anchor_scan.h"
#include "fn_bounds.h"
#include "proc_guard.h"
#include "sig_scan.h"

namespace lp {

std::vector<HookSpec>& HookSpecs() {
    static std::vector<HookSpec> specs;
    return specs;
}

int ApplyHookSpecs(const ModuleView& m, std::vector<Hook>& installed) {
    if (!m.valid()) return 0;
    int ok = 0;
    for (const HookSpec& spec : HookSpecs()) {
        uintptr_t addr = 0;
        if (!spec.anchor.empty()) {
            AnchorResult ar = ResolveAnchor(m, spec.anchor);
            if (ar.func && ar.refs == 1) {
                addr = ar.func;
                // .eh_frame FDE 起点校正（与 preload_main 的锚点校正保持一致）
                static thread_local const uint8_t* fbs_key = nullptr;
                static thread_local std::vector<FuncRange> fbs;
                if (fbs_key != m.text) {
                    fbs = CollectEhFrameRanges(m.path, m.base);
                    fbs_key = m.text;
                }
                if (!fbs.empty()) {
                    const uintptr_t sn = SnapToFuncStart(fbs, addr);
                    if (sn != addr) {
                        LogLine("[hook] %s : anchor snapped 0x%llx -> 0x%llx (eh_frame)",
                                spec.name.c_str(),
                                static_cast<unsigned long long>(addr),
                                static_cast<unsigned long long>(sn));
                        addr = sn;
                    }
                }
            } else {
                LogLine("[hook] %s : anchor '%s' unresolved (str=%d refs=%zu func=%d)",
                        spec.name.c_str(), spec.anchor.c_str(), ar.str_addr ? 1 : 0,
                        ar.refs, ar.func ? 1 : 0);
                continue;
            }
        } else {
            Pattern p = ParsePattern(spec.pattern.c_str());
            if (!p.valid()) {
                LogLine("[hook] %s : invalid pattern", spec.name.c_str());
                continue;
            }
            addr = FindNth(m.text, m.text_size, p, spec.nth);
            if (!addr) {
                LogLine("[hook] %s : pattern not found (nth=%zu)", spec.name.c_str(), spec.nth);
                continue;
            }
        }
        void* detour = spec.detour;
        if (!detour && spec.resolve) detour = spec.resolve(addr);
        if (!detour) {
            LogLine("[hook] %s : no detour target", spec.name.c_str());
            continue;
        }
        Hook h;
        const char* err = nullptr;
        if (!InstallHook(reinterpret_cast<void*>(addr), detour, h, &err)) {
            LogLine("[hook] %s : install failed @0x%llx : %s", spec.name.c_str(),
                    static_cast<unsigned long long>(addr), err ? err : "?");
            continue;
        }
        uint64_t rva = 0;
        AddrToRva(m, addr, rva);
        LogLine("[hook] %s : installed @0x%llx rva=0x%llx saved=%zu abs=%d",
                spec.name.c_str(), static_cast<unsigned long long>(addr),
                static_cast<unsigned long long>(rva), h.saved_len, h.abs_jmp ? 1 : 0);
        installed.push_back(h);
        ++ok;
    }
    return ok;
}

}  // namespace lp
