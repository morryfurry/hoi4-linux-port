// port_hooks.h — 签名表注册与安装（替代原项目 298 条 0-RVA 钩子表）。
// 平台层就绪；具体 ELF 特征码与 detour 由平台移植时逐条登记。
#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "elf_view.h"
#include "hook_x64.h"

namespace lp {

struct HookSpec {
    std::string name;
    std::string pattern;     // IDA 风格 "48 8B 05 ?? ?? ?? ??"（与 anchor 二选一）
    std::string anchor;      // 字符串锚点：唯一 RIP-rel LEA 引用 → 函数入口
    size_t      nth = 0;     // 第几个匹配，默认 0
    void*       detour = nullptr;             // 非空：直接当跳转目标
    std::function<void*(uintptr_t)> resolve;  // 可选：按命中地址算 detour 目标
};

std::vector<HookSpec>& HookSpecs();

// 在当前模块可执行段内扫描每条 spec 并安装；返回成功数。
int ApplyHookSpecs(const ModuleView& m, std::vector<Hook>& installed);

}  // namespace lp
