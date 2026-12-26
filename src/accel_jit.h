// accel_jit.h — #7 Layer-2 W^X x86-64 触发器/公式 JIT（Linux 原生子集）+ K-SWI 标志索引
// + SSE2 民族精神扫描 + S-FOLD 离岸贸易折叠。
// 说明：原项目用 65,536 槽 4 路组相联缓存 + 8 类只读叶子内联；这里实现等价的
//       W^X（写时 RW、完成后 RX）x64 表达式 JIT 与线程本地标志哈希索引。
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace lp {

enum class JitOp : uint8_t {
    PushImm = 0,  // push imm64
    LoadArg,      // push args[i]  (imm = index)
    Add,
    Sub,
    Mul,
    And,
    Or,
    Xor,
    CmpLt,        // push (a < b)
    CmpEq,        // push (a == b)
    Ret,          // pop rax; ret
};

struct JitInstr {
    JitOp op = JitOp::Ret;
    int64_t imm = 0;
};

class TriggerJit {
public:
    TriggerJit() = default;
    ~TriggerJit();
    TriggerJit(const TriggerJit&) = delete;
    TriggerJit& operator=(const TriggerJit&) = delete;

    bool Build(const std::vector<JitInstr>& code, std::string* err = nullptr);
    int64_t Eval(const int64_t* args) const;
    bool ok() const { return code_ != nullptr; }
    size_t CodeSize() const { return size_; }

private:
    void* code_ = nullptr;
    size_t size_ = 0;
};

// K-SWI：线程本地标志哈希索引（256 槽直接映射，O(1) 查询）
class FlagIndex {
public:
    void Set(uint32_t id);
    bool Has(uint32_t id) const;
    void Clear();

private:
    struct Slot { uint32_t key = 0; uint8_t used = 0; };
    Slot slots_[256];
};

// 基线 SSE2 静态民族精神扫描（找第一个非零位）
int SpiritScanSse2(const uint32_t* a, size_t n);

// S-FOLD：把「遍历所有条目、只累加匹配 target 的值」折叠成先过滤后累加
uint64_t FoldTradeUpdate(const uint32_t* keys, const uint32_t* vals, size_t n,
                         uint32_t target);

}  // namespace lp
