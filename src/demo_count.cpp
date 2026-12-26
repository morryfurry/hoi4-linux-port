// demo_count.cpp
#include "demo_count.h"

#include <sys/mman.h>
#include <unistd.h>

#include <cstring>

namespace lp {

namespace {
constexpr size_t kStubSize = 31;
constexpr size_t kSlotOff = 23;  // abs64 tramp 槽在桩内的偏移
constexpr size_t kPage = 4096;
}  // namespace

void* MakeCountDetour(uint64_t* counter) {
    if (!counter) return nullptr;
    void* mem = mmap(nullptr, kPage, PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) return nullptr;
    uint8_t* p = static_cast<uint8_t*>(mem);
    size_t o = 0;
    p[o++] = 0x9C;                       // pushfq
    p[o++] = 0x50;                       // push rax
    p[o++] = 0x48; p[o++] = 0xB8;        // movabs rax, imm64
    uint64_t caddr = reinterpret_cast<uint64_t>(counter);
    std::memcpy(p + o, &caddr, 8); o += 8;
    p[o++] = 0x48; p[o++] = 0xFF; p[o++] = 0x00;  // inc qword ptr [rax]
    p[o++] = 0x58;                       // pop rax
    p[o++] = 0x9D;                       // popfq
    p[o++] = 0xFF; p[o++] = 0x25;        // jmp qword ptr [rip+0]
    p[o++] = 0x00; p[o++] = 0x00; p[o++] = 0x00; p[o++] = 0x00;
    // o == kSlotOff == 23
    uint64_t tramp = 0;
    std::memcpy(p + o, &tramp, 8);
    __builtin___clear_cache(reinterpret_cast<char*>(p), reinterpret_cast<char*>(p + kStubSize));
    return mem;
}

bool BindCountDetour(void* stub, void* tramp) {
    if (!stub || !tramp) return false;
    uint8_t* p = static_cast<uint8_t*>(stub);
    uint64_t t = reinterpret_cast<uint64_t>(tramp);
    std::memcpy(p + kSlotOff, &t, 8);
    return true;
}

}  // namespace lp
