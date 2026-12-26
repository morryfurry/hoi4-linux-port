// accel_threadpool.cpp
#include "accel_threadpool.h"

#include <sys/mman.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

#include "accel_probe.h"
#include "proc_guard.h"

namespace lp {
namespace {

constexpr const char* kThreadLimitAnchor =
    "Cannot create more than max number of task threads";

}  // namespace

bool PatchExecByte(void* addr, uint8_t expect, uint8_t value, const char** err) {
    if (!addr) {
        if (err) *err = "null addr";
        return false;
    }
    const uintptr_t page = reinterpret_cast<uintptr_t>(addr) & ~uintptr_t(0xFFF);
    if (mprotect(reinterpret_cast<void*>(page), 4096,
                 PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
        if (err) *err = std::strerror(errno);
        return false;
    }
    uint8_t* p = static_cast<uint8_t*>(addr);
    if (*p != expect) {
        mprotect(reinterpret_cast<void*>(page), 4096, PROT_READ | PROT_EXEC);
        if (err) *err = "unexpected byte";
        return false;
    }
    *p = value;
    __builtin___clear_cache(reinterpret_cast<char*>(addr), reinterpret_cast<char*>(addr) + 1);
    if (mprotect(reinterpret_cast<void*>(page), 4096, PROT_READ | PROT_EXEC) != 0) {
        if (err) *err = std::strerror(errno);
        return false;
    }
    return true;
}

ThreadPoolResult EnableThreadPool(const ModuleView& mv,
                                  const std::vector<AnchorResult>& anchors,
                                  const ThreadPoolOptions& o) {
    ThreadPoolResult r;
    if (o.install_probe) {
        ProbeRegisterAnchors(anchors, {kThreadLimitAnchor});
        r.probe_registered = true;
    }
    if (!o.patch_cap) {
        r.note = "patch_cap=false";
        return r;
    }
    if (!mv.valid()) {
        r.note = "invalid module view";
        return r;
    }
    if (o.cap < 1 || o.cap > 127) {
        r.note = "cap out of range 1..127";
        return r;
    }
    const uintptr_t addr = mv.base + kThreadLimitCapRva;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(addr);
    // 校验 cmp $0x40,%eax 的 imm8 + 后面的 jl：地址指向 0x40 字节，前两字节是 83 F8
    if (p[-2] != 0x83 || p[-1] != 0xF8 || p[0] != 0x40 || p[1] != 0x7C) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "signature mismatch: %02X %02X %02X %02X", p[-2], p[-1],
                      p[0], p[1]);
        r.note = buf;
        return r;
    }
    r.old_cap = 0x40;
    r.new_cap = o.cap;
    const char* err = nullptr;
    if (!PatchExecByte(reinterpret_cast<void*>(addr), 0x40, static_cast<uint8_t>(o.cap), &err)) {
        r.note = err ? err : "patch failed";
        return r;
    }
    r.patched = true;
    char buf[128];
    std::snprintf(buf, sizeof buf, "rva=0x%llx old=0x40 new=0x%02X",
                  static_cast<unsigned long long>(kThreadLimitCapRva), o.cap & 0xFF);
    r.note = buf;
    LogLine("[threadpool] cap patched %s", buf);
    return r;
}

uint64_t ThreadPoolLimitHits() {
    return ProbeCount(kThreadLimitAnchor);
}

}  // namespace lp
