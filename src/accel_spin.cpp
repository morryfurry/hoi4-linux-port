// accel_spin.cpp — 任务队列空表自旋环改造（Linux 原生）。
// 两种模式：
//   yield 模式：空表则 sched_yield（syscall 24）后回环（默认，原实现）。
//   sleep 模式：空表则 nanosleep({0, sleep_us*1000}) 后回环 —— 把空转线程真正让出给主线程。
#include "accel_spin.h"

#include <sys/mman.h>
#include <unistd.h>

#include <cstring>

#include "proc_guard.h"

namespace lp {
namespace {

constexpr size_t kPage = 4096;
constexpr size_t kTrampSlot = 128;   // 每个环的跳板占 128 字节

uintptr_t AllocNear(uintptr_t target, size_t size) {
    const uintptr_t tp = target & ~(static_cast<uintptr_t>(kPage) - 1);
    const uintptr_t limit = 0x7FFF0000ull;
    for (uintptr_t d = kPage; d < limit; d += kPage) {
        uintptr_t cands[2] = {tp + d, tp - d};
        for (uintptr_t c : cands) {
            if (c == 0) continue;
            void* p = mmap(reinterpret_cast<void*>(c), size,
                           PROT_READ | PROT_WRITE | PROT_EXEC,
                           MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
            if (p == MAP_FAILED) continue;
            if (reinterpret_cast<uintptr_t>(p) != c) { munmap(p, size); continue; }
            return c;
        }
    }
    return 0;
}

bool MatchSpin17(const uint8_t* p, uintptr_t site) {
    if (p[0] != 0xF3 || p[1] != 0x90) return false;               // pause
    if (p[2] != 0x48 && p[2] != 0x49) return false;               // REX.W (+R)：rcx
    if (p[3] != 0x8B || p[4] != 0x8C) return false;               // mov rcx,[SIB+disp32]
    if (p[10] != 0x48 || p[11] != 0x85 || p[12] != 0xC9) return false;   // test rcx,rcx
    if (p[13] != 0x75) return false;                               // jne rel8
    if (p[15] != 0xEB) return false;                               // jmp rel8
    const int8_t back = static_cast<int8_t>(p[16]);
    if (static_cast<uintptr_t>(static_cast<intptr_t>(site + 17) + back) != site) return false;
    const int8_t jne = static_cast<int8_t>(p[14]);
    if (jne >= 0) return false;                                    // 回跳
    return true;
}

struct Cursor {
    uint8_t* p;
    size_t n = 0;
    void b(uint8_t v) { p[n++] = v; }
    void b4(int32_t v) { std::memcpy(p + n, &v, 4); n += 4; }
    void b8(int64_t v) { std::memcpy(p + n, &v, 8); n += 8; }
    uintptr_t here() const { return reinterpret_cast<uintptr_t>(p + n); }
};

// 造跳板。site 是原环头（已被改写成 jmp 跳板），trampoline 内保留原 13 字节语义。
// 退回原代码的两条边：retry = site+15+int8(site[14])（有数据时回到 xchg 重试）；
// back = site（空表时回到环头，即再次进跳板）。
bool BuildTramp(uint8_t* tr, const uint8_t* site, uintptr_t site_addr,
                uintptr_t tramp_addr, int sleep_us) {
    Cursor c{tr};
    // 原语义：pause; mov rcx,[...]; test rcx,rcx
    std::memcpy(tr, site, 13);
    c.n = 13;
    // jne rel32 -> retry
    const uintptr_t retry = static_cast<uintptr_t>(
        static_cast<intptr_t>(site_addr + 15) + static_cast<int8_t>(site[14]));
    c.b(0x0F); c.b(0x85);
    const uintptr_t jne_next = c.here() + 4;
    c.b4(static_cast<int32_t>(static_cast<int64_t>(retry) - static_cast<int64_t>(jne_next)));

    if (sleep_us > 0) {
        // 保存调用者保存寄存器
        c.b(0x50);            // push rax
        c.b(0x51);            // push rcx
        c.b(0x52);            // push rdx
        c.b(0x56);            // push rsi
        c.b(0x57);            // push rdi
        c.b(0x41); c.b(0x53); // push r11
        c.b(0xB8); c.b4(35);  // mov eax, 35 (nanosleep)
        c.b(0x48); c.b(0x8D); c.b(0x3D); // lea rdi,[rip+disp32]
        const uintptr_t ts_addr = tramp_addr + kTrampSlot - 16; // 末尾 16 字节放 timespec
        const uintptr_t disp_next = c.here() + 4;
        c.b4(static_cast<int32_t>(static_cast<int64_t>(ts_addr) - static_cast<int64_t>(disp_next)));
        c.b(0x31); c.b(0xF6); // xor esi,esi
        c.b(0x0F); c.b(0x05); // syscall
        c.b(0x41); c.b(0x5B); // pop r11
        c.b(0x5F);            // pop rdi
        c.b(0x5E);            // pop rsi
        c.b(0x5A);            // pop rdx
        c.b(0x59);            // pop rcx
        c.b(0x58);            // pop rax
        // timespec 放末尾
        std::memset(tr + kTrampSlot - 16, 0, 16);
        int64_t nsec = static_cast<int64_t>(sleep_us) * 1000;
        std::memcpy(tr + kTrampSlot - 8, &nsec, 8);
    } else {
        // 空表：push rax; mov eax,24; syscall; pop rax
        c.b(0x50);
        c.b(0xB8); c.b4(24);
        c.b(0x0F); c.b(0x05);
        c.b(0x58);
    }
    // jmp 回环头（site）
    c.b(0xE9);
    const uintptr_t back_next = c.here() + 4;
    c.b4(static_cast<int32_t>(static_cast<int64_t>(site_addr) - static_cast<int64_t>(back_next)));
    __builtin___clear_cache(reinterpret_cast<char*>(tr), reinterpret_cast<char*>(tr + c.n));
    return c.n <= kTrampSlot - 16;
}

bool PatchOne(uint8_t* site, uint8_t* tr_page, size_t slot, int sleep_us) {
    const uintptr_t s = reinterpret_cast<uintptr_t>(site);
    uint8_t* tr = tr_page + slot * kTrampSlot;
    const uintptr_t tr_addr = reinterpret_cast<uintptr_t>(tr);
    if (!BuildTramp(tr, site, s, tr_addr, sleep_us)) return false;

    const int64_t rel = static_cast<int64_t>(tr_addr) - static_cast<int64_t>(s + 5);
    if (rel < INT32_MIN || rel > INT32_MAX) return false;
    const uintptr_t page = s & ~(static_cast<uintptr_t>(kPage) - 1);
    if (mprotect(reinterpret_cast<void*>(page), kPage,
                 PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
        return false;
    }
    site[0] = 0xE9;
    const int32_t r32 = static_cast<int32_t>(rel);
    std::memcpy(site + 1, &r32, 4);
    std::memset(site + 5, 0x90, 12);
    __builtin___clear_cache(reinterpret_cast<char*>(site), reinterpret_cast<char*>(site + 17));
    mprotect(reinterpret_cast<void*>(page), kPage, PROT_READ | PROT_EXEC);
    return true;
}

}  // namespace

SpinYieldResult InstallSpinYield(const void* text, size_t text_size,
                                 const SpinYieldOptions& o) {
    SpinYieldResult r;
    if (!o.enable || !text || text_size < 32) return r;
    const uint8_t* base = static_cast<const uint8_t*>(text);
    uint8_t* tramp_page = nullptr;
    size_t slot = 0;
    const int hz_sleep = o.sleep_us > 0 ? o.sleep_us : 0;
    for (size_t i = 0; i + 17 <= text_size; ++i) {
        if (base[i] != 0xF3 || base[i + 1] != 0x90) continue;
        const uintptr_t site = reinterpret_cast<uintptr_t>(base + i);
        if (!MatchSpin17(base + i, site)) continue;
        if (!tramp_page) {
            const uintptr_t tp = AllocNear(site, kPage * 4);
            if (!tp) {
                LogLine("[spin] tramp alloc failed");
                ++r.failed;
                break;
            }
            tramp_page = reinterpret_cast<uint8_t*>(tp);
        }
        const size_t cap = 4 * kPage / kTrampSlot;
        if (slot >= cap) { ++r.failed; continue; }
        if (PatchOne(const_cast<uint8_t*>(base + i), tramp_page, slot, hz_sleep)) {
            ++slot;
            ++r.patched;
            if (!r.first_site) r.first_site = site;
            LogLine("[spin] patch site=0x%llx rva=%llx mode=%s us=%d",
                    static_cast<unsigned long long>(site),
                    static_cast<unsigned long long>(site - reinterpret_cast<uintptr_t>(text)),
                    hz_sleep > 0 ? "nanosleep" : "yield", hz_sleep);
        } else {
            ++r.failed;
        }
    }
    LogLine("[spin] patched=%d failed=%d sleep_us=%d", r.patched, r.failed, hz_sleep);
    return r;
}

namespace {

bool MatchLockAddl(const uint8_t* p) {
    static const uint8_t kPat[10] = {0xF0, 0x41, 0x83, 0x84, 0x15,
                                     0x80, 0x01, 0x00, 0x00, 0x01};
    return std::memcmp(p, kPat, 10) == 0;
}

}  // namespace

LockStripResult InstallLockStrip(const void* text, size_t text_size) {
    LockStripResult r;
    if (!text || text_size < 10) return r;
    const uint8_t* base = static_cast<const uint8_t*>(text);
    for (size_t i = 0; i + 10 <= text_size; ++i) {
        if (!MatchLockAddl(base + i)) continue;
        uint8_t* site = const_cast<uint8_t*>(base + i);
        const uintptr_t page = reinterpret_cast<uintptr_t>(site) & ~(static_cast<uintptr_t>(kPage) - 1);
        if (mprotect(reinterpret_cast<void*>(page), kPage,
                     PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
            ++r.failed;
            continue;
        }
        site[0] = 0x90;  // nop 前缀替换 lock 前缀
        __builtin___clear_cache(reinterpret_cast<char*>(site), reinterpret_cast<char*>(site + 10));
        mprotect(reinterpret_cast<void*>(page), kPage, PROT_READ | PROT_EXEC);
        ++r.patched;
        if (!r.first_site) r.first_site = reinterpret_cast<uintptr_t>(site);
        LogLine("[lockstrip] patch site=0x%llx rva=%llx",
                static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(site)),
                static_cast<unsigned long long>(site - base));
    }
    return r;
}

}  // namespace lp
