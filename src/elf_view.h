// elf_view.h — ELF 模块视图：替代 sig_engine::PeView 的 Linux 侧实现。
// 通过 dl_iterate_phdr 拿到已加载模块的 load bias 与 PT_LOAD 段，
// 提供可执行段的基址/长度/Build-ID 与边界校验。
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace lp {

struct Segment {
    uintptr_t addr = 0;
    size_t    size = 0;
    uint32_t  flags = 0;  // PF_R/PF_W/PF_X
};

struct ModuleView {
    std::string    name;        // basename，例如 "hoi4"
    std::string    path;        // 绝对路径
    uintptr_t      base = 0;    // load bias (dlpi_addr)
    const uint8_t* text = nullptr;      // 可执行段起点
    size_t         text_size = 0;       // 可执行段长度 (p_memsz)
    std::string    build_id;             // .note.gnu.build-id 十六进制；无则空
    uintptr_t      image_lo = 0;         // PT_LOAD 覆盖范围（低端）：用于 .rodata 字符串搜索
    uintptr_t      image_hi = 0;         // PT_LOAD 覆盖范围（高端，开区间）
    std::vector<Segment> segs;           // 各个 PT_LOAD 段（段间可能有未映射空洞，搜索按段走）
    bool valid() const { return text != nullptr && text_size >= 16; }
};

// 通过地址反查所属模块（地址在哪个模块的任一段内）。
bool FindModuleByAddress(uintptr_t addr, ModuleView& out);
// 按 basename 或 basename 前缀匹配（如 "hoi4" 命中 "hoi4"）。
bool FindModuleByName(const std::string& needle, ModuleView& out);
// 列出所有已加载模块（诊断/日志用）。
std::vector<ModuleView> ListModules();
// 校验 [addr, addr+len) 完整落在该模块的可执行段内。
bool RangeInText(const ModuleView& m, uintptr_t addr, size_t len);
// 把地址转为模块内偏移（RVA），不在模块内返回 false。
bool AddrToRva(const ModuleView& m, uintptr_t addr, uint64_t& rva);
// 模块内偏移转地址。
uintptr_t RvaToAddr(const ModuleView& m, uint64_t rva);

}  // namespace lp
