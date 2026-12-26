// hook_x64.cpp
#include "hook_x64.h"

#include <sys/mman.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "x64_len.h"

namespace lp {

namespace {

constexpr size_t kPage = 4096;
constexpr size_t kStubOff = 0;    // 12 字节：48 B8 imm64; FF E0
constexpr size_t kTrampOff = 32;  // 前导拷贝 + 12 字节跳回
constexpr size_t kMaxPrologue = 32;

int PageProt(uintptr_t addr) {
    std::ifstream f("/proc/self/maps");
    if (!f) return -1;
    std::string line;
    while (std::getline(f, line)) {
        unsigned long long s = 0, e = 0;
        char perms[8]{};
        if (std::sscanf(line.c_str(), "%llx-%llx %7s", &s, &e, perms) != 3) continue;
        if (addr >= s && addr < e) {
            int p = 0;
            if (perms[0] == 'r') p |= PROT_READ;
            if (perms[1] == 'w') p |= PROT_WRITE;
            if (perms[2] == 'x') p |= PROT_EXEC;
            return p;
        }
    }
    return -1;
}

uintptr_t AllocNear(uintptr_t target, size_t size, size_t* out_tries) {
    const uintptr_t tp = target & ~(static_cast<uintptr_t>(kPage) - 1);
    const uintptr_t limit = 0x7FFF0000ull;  // rel32 可达范围的安全边界
    size_t tries = 0;
    for (uintptr_t d = kPage; d < limit; d += kPage) {
        uintptr_t cands[2] = {tp + d, tp - d};
        for (uintptr_t c : cands) {
            ++tries;
            if (c == 0) continue;
            void* p = mmap(reinterpret_cast<void*>(c), size, PROT_READ | PROT_WRITE | PROT_EXEC,
                           MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
            if (p == MAP_FAILED) continue;
            if (reinterpret_cast<uintptr_t>(p) != c) {
                munmap(p, size);
                continue;
            }
            if (out_tries) *out_tries = tries;
            return c;
        }
    }
    if (out_tries) *out_tries = tries;
    return 0;
}

void WriteAbsJmp(uint8_t* dst, uintptr_t dest) {
    // 48 B8 <imm64> FF E0   (movabs rax, dest; jmp rax)
    dst[0] = 0x48;
    dst[1] = 0xB8;
    std::memcpy(dst + 2, &dest, 8);
    dst[10] = 0xFF;
    dst[11] = 0xE0;
}

bool RelocatePrologue(uint8_t* dst, const uint8_t* src, size_t saved_len,
                      DecodedInsn* ins, int nins, const char** err) {
    size_t s_off = 0, d_off = 0;
    for (int i = 0; i < nins; ++i) {
        const DecodedInsn& d = ins[i];
        std::memcpy(dst + d_off, src + s_off, d.len);
        if (d.rel32) {
            int32_t old = 0;
            std::memcpy(&old, src + s_off + d.len - 4, 4);
            int64_t nd = static_cast<int64_t>(old) +
                         static_cast<int64_t>(reinterpret_cast<uintptr_t>(dst + d_off)) -
                         static_cast<int64_t>(reinterpret_cast<uintptr_t>(src + s_off));
            if (nd < INT32_MIN || nd > INT32_MAX) {
                if (err) *err = "rel32 out of range after relocation";
                return false;
            }
            int32_t n32 = static_cast<int32_t>(nd);
            std::memcpy(dst + d_off + d.len - 4, &n32, 4);
        }
        if (d.rel8) {
            int8_t old = 0;
            std::memcpy(&old, src + s_off + d.len - 1, 1);
            int64_t nd = static_cast<int64_t>(old) +
                         static_cast<int64_t>(reinterpret_cast<uintptr_t>(dst + d_off)) -
                         static_cast<int64_t>(reinterpret_cast<uintptr_t>(src + s_off));
            if (nd < INT8_MIN || nd > INT8_MAX) {
                if (err) *err = "rel8 out of range after relocation";
                return false;
            }
            int8_t n8 = static_cast<int8_t>(nd);
            std::memcpy(dst + d_off + d.len - 1, &n8, 1);
        }
        if (d.rip_rel) {
            int32_t old = 0;
            std::memcpy(&old, src + s_off + d.disp_off, 4);
            uintptr_t abs = reinterpret_cast<uintptr_t>(src + s_off + d.len) +
                            static_cast<uintptr_t>(static_cast<int64_t>(old));
            int64_t nd = static_cast<int64_t>(abs) -
                         static_cast<int64_t>(reinterpret_cast<uintptr_t>(dst + d_off + d.len));
            if (nd < INT32_MIN || nd > INT32_MAX) {
                if (err) *err = "rip-relative disp out of range after relocation";
                return false;
            }
            int32_t n32 = static_cast<int32_t>(nd);
            std::memcpy(dst + d_off + d.disp_off, &n32, 4);
        }
        s_off += d.len;
        d_off += d.len;
    }
    (void)saved_len;
    return true;
}

}  // namespace

bool InstallHook(void* target_ptr, void* detour_ptr, Hook& out, const char** err) {
    out = Hook{};
    if (!target_ptr || !detour_ptr) {
        if (err) *err = "null target or detour";
        return false;
    }
    uint8_t* t = static_cast<uint8_t*>(target_ptr);
    const uintptr_t taddr = reinterpret_cast<uintptr_t>(t);
    out.target = taddr;
    out.detour = detour_ptr;

    // 1) 解码前导指令直到覆盖 >= 5 字节（近跳）或 >= 14 字节（绝对跳）。
    DecodedInsn ins[16]{};
    int nins = 0;
    size_t off = 0;
    const size_t kMax = 64;
    while (off < 5 && off < kMax && nins < 16) {
        DecodedInsn d = DecodeInsn(t + off, kMax - off);
        if (!d.ok()) {
            if (err) *err = "cannot decode prologue instruction";
            return false;
        }
        ins[nins++] = d;
        off += d.len;
    }
    if (off < 5) {
        if (err) *err = "prologue shorter than 5 bytes";
        return false;
    }
    size_t saved_len = off;

    // 2) 分配跳板页。
    size_t tries = 0;
    uintptr_t block = AllocNear(taddr, kPage, &tries);
    bool abs_jmp = false;
    if (block == 0) {
        // 回退：需要 >= 14 字节前导，直接用 FF25 绝对跳。
        while (off < 14 && off < kMax && nins < 16) {
            DecodedInsn d = DecodeInsn(t + off, kMax - off);
            if (!d.ok()) {
                if (err) *err = "cannot decode prologue to 14 bytes for abs fallback";
                return false;
            }
            ins[nins++] = d;
            off += d.len;
        }
        if (off < 14) {
            if (err) *err = "no page near target and prologue < 14 bytes";
            return false;
        }
        saved_len = off;
        abs_jmp = true;
        void* p = mmap(nullptr, kPage, PROT_READ | PROT_WRITE | PROT_EXEC,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) {
            if (err) *err = "anonymous mmap failed for trampoline";
            return false;
        }
        block = reinterpret_cast<uintptr_t>(p);
    }
    out.block = block;
    out.abs_jmp = abs_jmp;

    uint8_t* stub = reinterpret_cast<uint8_t*>(block + kStubOff);
    uint8_t* tramp = reinterpret_cast<uint8_t*>(block + kTrampOff);
    out.stub = reinterpret_cast<uintptr_t>(stub);
    out.tramp = reinterpret_cast<uintptr_t>(tramp);

    // 3) 写 stub：跳 detour。
    WriteAbsJmp(stub, reinterpret_cast<uintptr_t>(detour_ptr));

    // 4) 写 trampoline：前导拷贝（含重定位）+ 跳回原函数。
    if (!RelocatePrologue(tramp, t, saved_len, ins, nins, err)) {
        munmap(reinterpret_cast<void*>(block), kPage);
        out.block = 0;
        return false;
    }
    WriteAbsJmp(tramp + saved_len, taddr + saved_len);
    size_t tramp_total = saved_len + 12;
    if (tramp_total + kTrampOff > kPage) {
        munmap(reinterpret_cast<void*>(block), kPage);
        out.block = 0;
        if (err) *err = "trampoline overflow";
        return false;
    }

    // 5) 保存原始字节并改写目标地址。
    std::memcpy(out.saved, t, saved_len);
    out.saved_len = saved_len;

    const int prot = PageProt(taddr);
    if (prot < 0) {
        munmap(reinterpret_cast<void*>(block), kPage);
        out.block = 0;
        if (err) *err = "cannot read target page protection";
        return false;
    }
    const uintptr_t pbase = taddr & ~(static_cast<uintptr_t>(kPage) - 1);
    const size_t plen = ((taddr + saved_len) - pbase + kPage - 1) & ~(static_cast<size_t>(kPage) - 1);
    if (mprotect(reinterpret_cast<void*>(pbase), plen, prot | PROT_WRITE) != 0) {
        munmap(reinterpret_cast<void*>(block), kPage);
        out.block = 0;
        if (err) *err = "mprotect(RW) failed";
        return false;
    }

    uint8_t patch[16]{};
    size_t patch_len = 0;
    if (!abs_jmp) {
        // E9 rel32 → stub
        patch[0] = 0xE9;
        int64_t rel = static_cast<int64_t>(block) - static_cast<int64_t>(taddr + 5);
        if (rel < INT32_MIN || rel > INT32_MAX) {
            mprotect(reinterpret_cast<void*>(pbase), plen, prot);
            munmap(reinterpret_cast<void*>(block), kPage);
            out.block = 0;
            if (err) *err = "stub out of rel32 range";
            return false;
        }
        int32_t rel32 = static_cast<int32_t>(rel);
        std::memcpy(patch + 1, &rel32, 4);
        patch_len = 5;
    } else {
        // FF 25 00 00 00 00 <abs64>   (jmp qword ptr [rip+0]) — 14 字节
        patch[0] = 0xFF;
        patch[1] = 0x25;
        patch[2] = 0x00; patch[3] = 0x00; patch[4] = 0x00; patch[5] = 0x00;
        uint64_t dest = reinterpret_cast<uint64_t>(detour_ptr);
        std::memcpy(patch + 6, &dest, 8);
        patch_len = 14;
    }
    for (size_t k = patch_len; k < saved_len; ++k) patch[k] = 0x90;
    std::memcpy(t, patch, saved_len);
    __builtin___clear_cache(reinterpret_cast<char*>(t), reinterpret_cast<char*>(t + saved_len));

    mprotect(reinterpret_cast<void*>(pbase), plen, prot);
    // W^X：跳板页写完即封为只读可执行，消除可写可执行页。
    (void)mprotect(reinterpret_cast<void*>(block), kPage, PROT_READ | PROT_EXEC);
    out.installed = true;
    return true;
}

bool RemoveHook(Hook& h) {
    if (!h.installed || !h.target) return false;
    uint8_t* t = reinterpret_cast<uint8_t*>(h.target);
    const int prot = PageProt(h.target);
    if (prot < 0) return false;
    const uintptr_t pbase = h.target & ~(static_cast<uintptr_t>(kPage) - 1);
    const size_t plen = ((h.target + h.saved_len) - pbase + kPage - 1) & ~(static_cast<size_t>(kPage) - 1);
    if (mprotect(reinterpret_cast<void*>(pbase), plen, prot | PROT_WRITE) != 0) return false;
    std::memcpy(t, h.saved, h.saved_len);
    __builtin___clear_cache(reinterpret_cast<char*>(t), reinterpret_cast<char*>(t + h.saved_len));
    mprotect(reinterpret_cast<void*>(pbase), plen, prot);
    if (h.block) munmap(reinterpret_cast<void*>(h.block), kPage);
    h.installed = false;
    h.block = 0;
    return true;
}

}  // namespace lp
