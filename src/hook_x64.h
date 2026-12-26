// hook_x64.h — ELF 模块内 x86-64 内联钩子（替代 sig_engine 的 Near-5 跳板）。
// 流程：解码前导指令 → 在目标 ±2GB 内分配 4K 跳板页 → 写 trampoline
//       → mprotect 目标页可写 → 打 E9 rel32 → 恢复页权限。
// 若邻近页分配失败，回退 14 字节 FF25 绝对跳（要求前导至少 14 字节可解码）。
#pragma once
#include <cstddef>
#include <cstdint>

namespace lp {

struct Hook {
    uintptr_t target = 0;      // 被钩函数地址
    void*     detour = nullptr;
    uintptr_t block  = 0;      // 跳板页基址
    uintptr_t stub   = 0;      // block + 0   : jmp detour
    uintptr_t tramp  = 0;      // block + 32  : 前导拷贝 + jmp back
    uint8_t   saved[64]{};     // 被覆盖的原始字节
    size_t    saved_len = 0;
    bool      installed = false;
    bool      abs_jmp = false; // true = 14 字节 FF25 回退路径
};

// 安装钩子；失败返回 false 并把 err 写为原因（err 可为 nullptr）。
bool InstallHook(void* target, void* detour, Hook& out, const char** err = nullptr);
// 卸载钩子；恢复原始字节并释放跳板页。
bool RemoveHook(Hook& h);

}  // namespace lp
