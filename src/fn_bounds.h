// fn_bounds.h — 用 .eh_frame（DWARF CFI FDE）拿到真实函数边界，替代锚点区间归并。
// 只解析 ELF64 .eh_frame（x86-64 GCC 默认：CIE 含 zR augmentation，FDE 编码 pcrel|sdata4），
// 返回运行时地址区间 [start, end)。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace lp {

struct FuncRange {
    uintptr_t start = 0;
    uintptr_t end = 0;
};

// 从磁盘上的 ELF 文件读 .eh_frame，按 load_base（dlpi_addr）换成运行时地址。
// 解析失败的条目跳过；返回按 start 升序、去掉重复。
std::vector<FuncRange> CollectEhFrameRanges(const std::string& elf_path, uintptr_t load_base);

// 沿 ref 找到覆盖 addr 的区间下标；找不到返回 -1。
int FindFuncRange(const std::vector<FuncRange>& fns, uintptr_t addr);

// 把任意函数内地址收到它所属 FDE 的起点；找不到则原样返回。
uintptr_t SnapToFuncStart(const std::vector<FuncRange>& fns, uintptr_t addr);

}  // namespace lp
