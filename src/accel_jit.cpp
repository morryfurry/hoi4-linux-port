// accel_jit.cpp — W^X x64 JIT + K-SWI + SSE2 扫描 + S-FOLD。
#include "accel_jit.h"

#include <sys/mman.h>

#include <emmintrin.h>

#include <cstring>

namespace lp {
namespace {

struct Emit {
    uint8_t* p = nullptr;
    size_t n = 0;
    void b(uint8_t v) { p[n++] = v; }
    void b4(int32_t v) { std::memcpy(p + n, &v, 4); n += 4; }
    void b8(int64_t v) { std::memcpy(p + n, &v, 8); n += 8; }
};

}  // namespace

TriggerJit::~TriggerJit() {
    if (code_) {
        ::munmap(code_, size_);
        code_ = nullptr;
        size_ = 0;
    }
}

bool TriggerJit::Build(const std::vector<JitInstr>& code, std::string* err) {
    if (code_) { ::munmap(code_, size_); code_ = nullptr; size_ = 0; }
    if (code.empty()) { if (err) *err = "empty program"; return false; }
    // 上界估算：每条指令最多 16 字节
    const size_t cap = 4096;
    void* mem = ::mmap(nullptr, cap, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) { if (err) *err = "mmap failed"; return false; }
    uint8_t* base = static_cast<uint8_t*>(mem);
    Emit e{base, 0};
    for (const JitInstr& in : code) {
        switch (in.op) {
            case JitOp::PushImm:
                e.b(0x48); e.b(0xB8); e.b8(in.imm);  // mov rax, imm64
                e.b(0x50);                            // push rax
                break;
            case JitOp::LoadArg: {
                if (in.imm < 0 || in.imm > 64) { ::munmap(mem, cap); if (err) *err = "bad arg index"; return false; }
                e.b(0x48); e.b(0x8B); e.b(0x87);      // mov rax, [rdi+disp32]
                e.b4(static_cast<int32_t>(in.imm * 8));
                e.b(0x50);                            // push rax
                break;
            }
            case JitOp::Add: case JitOp::Sub: case JitOp::Mul:
            case JitOp::And: case JitOp::Or: case JitOp::Xor:
            case JitOp::CmpLt: case JitOp::CmpEq: {
                e.b(0x59);  // pop rcx  (b)
                e.b(0x58);  // pop rax  (a)
                switch (in.op) {
                    case JitOp::Add: e.b(0x48); e.b(0x01); e.b(0xC8); break;  // add rax, rcx
                    case JitOp::Sub: e.b(0x48); e.b(0x29); e.b(0xC8); break;  // sub rax, rcx
                    case JitOp::Mul: e.b(0x48); e.b(0x0F); e.b(0xAF); e.b(0xC1); break;  // imul rax, rcx
                    case JitOp::And: e.b(0x48); e.b(0x21); e.b(0xC8); break;
                    case JitOp::Or:  e.b(0x48); e.b(0x09); e.b(0xC8); break;
                    case JitOp::Xor: e.b(0x48); e.b(0x31); e.b(0xC8); break;
                    case JitOp::CmpLt:
                        e.b(0x48); e.b(0x39); e.b(0xC8);  // cmp rax, rcx
                        e.b(0x0F); e.b(0x9C); e.b(0xC0);  // setl al
                        e.b(0x0F); e.b(0xB6); e.b(0xC0);  // movzx eax, al
                        break;
                    case JitOp::CmpEq:
                        e.b(0x48); e.b(0x39); e.b(0xC8);
                        e.b(0x0F); e.b(0x94); e.b(0xC0);  // sete al
                        e.b(0x0F); e.b(0xB6); e.b(0xC0);
                        break;
                    default: break;
                }
                e.b(0x50);  // push rax
                break;
            }
            case JitOp::Ret:
                e.b(0x58);  // pop rax
                e.b(0xC3);  // ret
                break;
        }
        if (e.n + 32 >= cap) { ::munmap(mem, cap); if (err) *err = "program too large"; return false; }
    }
    if (code.back().op != JitOp::Ret) { e.b(0x58); e.b(0xC3); }
    if (::mprotect(mem, cap, PROT_READ | PROT_EXEC) != 0) {
        ::munmap(mem, cap);
        if (err) *err = "mprotect RX failed";
        return false;
    }
    code_ = mem;
    size_ = cap;
    return true;
}

int64_t TriggerJit::Eval(const int64_t* args) const {
    if (!code_) return 0;
    using Fn = int64_t (*)(const int64_t*);
    const Fn fn = reinterpret_cast<Fn>(code_);
    return fn(args);
}

void FlagIndex::Set(uint32_t id) {
    const size_t idx = (static_cast<size_t>(id) * 2654435761u) & 255u;
    slots_[idx] = Slot{id, 1};
}

bool FlagIndex::Has(uint32_t id) const {
    const size_t idx = (static_cast<size_t>(id) * 2654435761u) & 255u;
    return slots_[idx].used && slots_[idx].key == id;
}

void FlagIndex::Clear() {
    for (int i = 0; i < 256; ++i) slots_[i] = Slot{};
}

int SpiritScanSse2(const uint32_t* a, size_t n) {
    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + i));
        if (_mm_movemask_epi8(_mm_cmpeq_epi32(v, _mm_setzero_si128())) != 0xFFFF) {
            for (size_t k = i; k < i + 4 && k < n; ++k) if (a[k]) return static_cast<int>(k);
        }
    }
    for (; i < n; ++i) if (a[i]) return static_cast<int>(i);
    return -1;
}

uint64_t FoldTradeUpdate(const uint32_t* keys, const uint32_t* vals, size_t n,
                         uint32_t target) {
    uint64_t s = 0;
    for (size_t i = 0; i < n; ++i) {
        if (keys[i] == target) s += vals[i];
    }
    return s;
}

}  // namespace lp
