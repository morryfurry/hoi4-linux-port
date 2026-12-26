// anchor_scan.h — 字符串锚点 → 引用点 → 函数入口（Linux ELF 版 ResolveUniqueStringFn）。
// 原项目在 PE 上用 FindUniqueStringRdata + 反查 RIP 相对 LEA 定位函数；
// 这里在同一 ELF 模块的 PT_LOAD 映射里做同一件事：
//   1. 在模块镜像中找 anchor 字符串（唯一）；
//   2. 扫 .text 里 [48|4c] 8D modrm(rip-rel) disp32，算目标地址，命中字符串地址；
//   3. 从引用点向前找 16 字节对齐、带常见 prologue 的函数入口。
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "elf_view.h"

namespace lp {

struct AnchorResult {
    std::string name;    // anchor 字符串
    uintptr_t   str_addr = 0;   // 字符串在模块内的地址
    uintptr_t   xref = 0;       // 唯一 RIP-rel LEA 引用点
    uintptr_t   func = 0;       // 推导出的函数入口
    size_t      refs = 0;       // 引用计数（>1 时不做唯一解析）
    uint64_t    func_rva = 0;   // 相对 load bias
};

// 在模块镜像 [image_lo, image_hi) 中找 anchor 字符串（要求唯一出现）。
uintptr_t FindAnchorString(const ModuleView& m, const char* anchor);

// 单趟遍历所有可读段，一次定位全部锚点字符串（命中两次的置 0）。
// 比逐锚点 std::search 少扫 N-1 遍镜像。
std::vector<uintptr_t> FindAnchorStrings(const ModuleView& m,
                                         const std::vector<const char*>& names);

// 找所有 rip-relative lea 引用 anchor 字符串的地址。
size_t CollectAnchorRefs(const ModuleView& m, uintptr_t str_addr,
                         std::vector<uintptr_t>& out);

// 从 xref 往回找函数入口（16 字节对齐 + 已知 prologue + 前导填充/ret 边界）。
uintptr_t FindFunctionStart(const ModuleView& m, uintptr_t xref,
                            size_t window = 0x8000);

// 一步到位：anchor → 唯一函数入口；失败时 func = 0、refs 填入引用数。
AnchorResult ResolveAnchor(const ModuleView& m, const std::string& anchor);

// 锚点字符串清单（批量解析/缓存用）。
const std::vector<const char*>& AnchorNames();

// 批量解析（日志/诊断用）。
std::vector<AnchorResult> ResolveAllAnchors(const ModuleView& m);

}  // namespace lp
