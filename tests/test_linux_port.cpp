// test_linux_port.cpp — ELF 平台层自测：模式解析/锚点扫描/长度解码/模块视图/内联钩子。
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/demo_count.h"
#include "../src/elf_view.h"
#include "../src/hook_x64.h"
#include "../src/proc_guard.h"
#include "../src/sig_scan.h"
#include "../src/x64_len.h"

using namespace lp;

static int g_fail = 0;
#define CHECK(cond, msg)                                                    \
    do {                                                                    \
        if (!(cond)) {                                                      \
            std::printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__);     \
            ++g_fail;                                                       \
        } else {                                                            \
            std::printf("ok  : %s\n", msg);                                 \
        }                                                                   \
    } while (0)

// ---- 被钩目标：12 个 nop 保证前导 >= 5 字节可解码 ----
extern "C" __attribute__((noinline)) int TargetFn(int x) {
    __asm__ volatile(
        "nop\n nop\n nop\n nop\n nop\n nop\n"
        "nop\n nop\n nop\n nop\n nop\n nop\n");
    return x * 3 + 1;
}

extern "C" __attribute__((noinline)) int DetourFn(int x) {
    return x * 100 + 7;
}

static void TestPattern() {
    Pattern p = ParsePattern("48 8B 05 ?? ?? ?? ?? 89");
    CHECK(p.valid(), "ParsePattern valid");
    CHECK(p.bytes.size() == 8, "ParsePattern length 8");
    CHECK(p.mask[0] == 1 && p.mask[3] == 0 && p.mask[7] == 1, "ParsePattern mask");

    uint8_t blob[] = {0x00, 0x48, 0x8B, 0x05, 0x11, 0x22, 0x33, 0x44, 0x89, 0x00,
                      0x48, 0x8B, 0x05, 0xAA, 0xBB, 0xCC, 0xDD, 0x89};
    const uintptr_t a0 = FindNth(blob, sizeof(blob), p, 0);
    const uintptr_t a1 = FindNth(blob, sizeof(blob), p, 1);
    CHECK(a0 == reinterpret_cast<uintptr_t>(blob + 1), "FindNth 0");
    CHECK(a1 == reinterpret_cast<uintptr_t>(blob + 10), "FindNth 1");
    CHECK(FindNth(blob, sizeof(blob), p, 2) == 0, "FindNth out of range");

    AnchorIndex idx;
    CHECK(idx.Build(blob, sizeof(blob), p), "AnchorIndex build");
    CHECK(idx.Find(0) == a0, "AnchorIndex find 0");
    CHECK(idx.Find(1) == a1, "AnchorIndex find 1");
}

static void TestDecode() {
    // 55                  push rbp
    // 48 89 E5            mov rbp, rsp
    // 48 83 EC 20         sub rsp, 0x20
    // E8 rel32            call
    // 48 8B 05 disp32     mov rax, [rip+disp32]
    // C3                  ret
    uint8_t code[] = {
        0x55,
        0x48, 0x89, 0xE5,
        0x48, 0x83, 0xEC, 0x20,
        0xE8, 0x10, 0x00, 0x00, 0x00,
        0x48, 0x8B, 0x05, 0x20, 0x00, 0x00, 0x00,
        0xC3,
    };
    size_t off = 0;
    auto d0 = DecodeInsn(code, sizeof(code));
    CHECK(d0.ok() && d0.len == 1, "decode push rbp");
    off += d0.len;
    auto d1 = DecodeInsn(code + off, sizeof(code) - off);
    CHECK(d1.ok() && d1.len == 3, "decode mov rbp,rsp");
    off += d1.len;
    auto d2 = DecodeInsn(code + off, sizeof(code) - off);
    CHECK(d2.ok() && d2.len == 4, "decode sub rsp,imm8");
    off += d2.len;
    auto d3 = DecodeInsn(code + off, sizeof(code) - off);
    CHECK(d3.ok() && d3.len == 5 && d3.rel32, "decode call rel32");
    off += d3.len;
    auto d4 = DecodeInsn(code + off, sizeof(code) - off);
    CHECK(d4.ok() && d4.len == 7 && d4.rip_rel && d4.disp_off == 3, "decode rip-rel disp32");
    off += d4.len;
    auto d5 = DecodeInsn(code + off, sizeof(code) - off);
    CHECK(d5.ok() && d5.len == 1, "decode ret");
    CHECK(!DecodeInsn(nullptr, 8).ok(), "decode null fail-closed");
}

static void TestModule() {
    const std::string self = SelfExeName();
    ModuleView m;
    bool found = FindModuleByName(self, m);
    CHECK(found, "FindModuleByName(self)");
    if (found) {
        CHECK(m.valid(), "ModuleView valid");
        uintptr_t t = reinterpret_cast<uintptr_t>(m.text);
        CHECK(RangeInText(m, t, 16), "RangeInText start");
        CHECK(!RangeInText(m, t + m.text_size, 16), "RangeInText past end");
        uint64_t rva = 0;
        CHECK(AddrToRva(m, t, rva) && rva == static_cast<uint64_t>(t - m.base), "AddrToRva");
    }
    auto all = ListModules();
    CHECK(all.size() >= 2, "ListModules >= 2");
    std::printf("info: modules=%zu exe=%s\n", all.size(), self.c_str());
}

static void TestHook() {
    typedef int (*Fn)(int);
    Fn orig = &TargetFn;
    const int before = orig(10);
    CHECK(before == 31, "TargetFn original semantics");

    Hook h;
    const char* err = nullptr;
    bool ok = InstallHook(reinterpret_cast<void*>(orig),
                          reinterpret_cast<void*>(&DetourFn), h, &err);
    CHECK(ok, err ? err : "InstallHook");
    if (!ok) return;
    std::printf("info: hook target=0x%llx stub=0x%llx tramp=0x%llx saved=%zu abs=%d\n",
                static_cast<unsigned long long>(h.target),
                static_cast<unsigned long long>(h.stub),
                static_cast<unsigned long long>(h.tramp),
                h.saved_len, h.abs_jmp ? 1 : 0);
    CHECK(h.detour != nullptr && h.stub != 0 && h.tramp != 0, "hook fields populated");

    Fn patched = &TargetFn;
    const int hooked = patched(10);
    CHECK(hooked == 1007, "DetourFn via patch");

    Fn tramp_fn = reinterpret_cast<Fn>(h.tramp);
    const int via_tramp = tramp_fn(10);
    CHECK(via_tramp == 31, "trampoline runs original prologue + tail");

    CHECK(RemoveHook(h), "RemoveHook");
    const int after = orig(10);
    CHECK(after == 31, "TargetFn restored after unhook");
}

static void TestCountDetour() {
    typedef int (*Fn)(int);
    Fn orig = &TargetFn;
    static uint64_t counter = 0;
    void* stub = MakeCountDetour(&counter);
    CHECK(stub != nullptr, "MakeCountDetour");
    if (!stub) return;
    Hook h;
    const char* err = nullptr;
    const bool ok = InstallHook(reinterpret_cast<void*>(orig), stub, h, &err);
    CHECK(ok, err ? err : "InstallHook(count)");
    if (!ok) return;
    CHECK(BindCountDetour(stub, reinterpret_cast<void*>(h.tramp)), "BindCountDetour");
    Fn f = &TargetFn;
    const int before = static_cast<int>(counter);
    const int r1 = f(1);
    const int r2 = f(2);
    const int r3 = f(3);
    CHECK(r1 == 4 && r2 == 7 && r3 == 10, "count detour passthrough results");
    CHECK(static_cast<int>(counter) - before == 3, "count detour increments 3 times");
    CHECK(RemoveHook(h), "RemoveHook(count)");
}

int main() {
    TestPattern();
    TestDecode();
    TestModule();
    TestHook();
    TestCountDetour();
    std::printf("%s (%d failures)\n", g_fail ? "TESTS FAILED" : "ALL TESTS PASSED", g_fail);
    return g_fail ? 1 : 0;
}
