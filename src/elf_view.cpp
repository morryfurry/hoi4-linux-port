// elf_view.cpp — dl_iterate_phdr 实现的 ELF 模块枚举。
#include "elf_view.h"

#include <link.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace lp {

namespace {

std::string ReadLinkSelf() {
    char buf[4096]{};
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return {};
    return std::string(buf, static_cast<size_t>(n));
}

std::string Basename(const std::string& p) {
    size_t pos = p.find_last_of('/');
    return pos == std::string::npos ? p : p.substr(pos + 1);
}

std::string HexBytes(const uint8_t* p, size_t n) {
    static const char* kD = "0123456789abcdef";
    std::string s;
    s.reserve(n * 2);
    for (size_t i = 0; i < n; ++i) {
        s.push_back(kD[p[i] >> 4]);
        s.push_back(kD[p[i] & 0xF]);
    }
    return s;
}

// 从 PT_NOTE 段里抓 NT_GNU_BUILD_ID (type 3)。
std::string ExtractBuildId(const dl_phdr_info* info) {
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr)& ph = info->dlpi_phdr[i];
        if (ph.p_type != PT_NOTE) continue;
        const auto* note = reinterpret_cast<const uint8_t*>(info->dlpi_addr + ph.p_vaddr);
        size_t off = 0;
        while (off + 12 <= ph.p_memsz) {
            ElfW(Nhdr) nh{};
            std::memcpy(&nh, note + off, sizeof(nh));
            off += sizeof(nh);
            if (off + nh.n_namesz + nh.n_descsz > ph.p_memsz) break;
            const uint8_t* name = note + off;
            const uint8_t* desc = name + ((nh.n_namesz + 3) & ~3u);
            if (nh.n_type == NT_GNU_BUILD_ID &&
                nh.n_namesz == 4 && std::memcmp(name, "GNU", 3) == 0) {
                return HexBytes(desc, nh.n_descsz);
            }
            off += ((nh.n_namesz + 3) & ~3u) + ((nh.n_descsz + 3) & ~3u);
        }
    }
    return {};
}

struct Ctx {
    const void* addr = nullptr;
    const char* needle = nullptr;
    uintptr_t owner_base = 0;
    size_t owner_size = 0;
    ModuleView* out = nullptr;
    bool matched = false;
    std::vector<ModuleView>* list = nullptr;
};

// 一个模块的可执行段（可能多个，取第一个 PT_LOAD+PF_X 作为 text，其余记入 list 时的 text 不变）。
ModuleView BuildView(const dl_phdr_info* info) {
    ModuleView m;
    m.path = info->dlpi_name && info->dlpi_name[0] ? info->dlpi_name : ReadLinkSelf();
    m.name = Basename(m.path);
    m.base = static_cast<uintptr_t>(info->dlpi_addr);
    uintptr_t lo = UINTPTR_MAX, hi = 0;
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr)& ph = info->dlpi_phdr[i];
        if (ph.p_type != PT_LOAD) continue;
        uintptr_t s = m.base + static_cast<uintptr_t>(ph.p_vaddr);
        uintptr_t e = s + static_cast<uintptr_t>(ph.p_memsz);
        if (s < lo) lo = s;
        if (e > hi) hi = e;
        Segment seg;
        seg.addr = s;
        seg.size = static_cast<size_t>(ph.p_memsz);
        seg.flags = ph.p_flags;
        m.segs.push_back(seg);
        if (ph.p_flags & PF_X) {
            if (m.text == nullptr) {
                m.text = reinterpret_cast<const uint8_t*>(s);
                m.text_size = static_cast<size_t>(ph.p_memsz);
            }
        }
    }
    m.image_lo = lo == UINTPTR_MAX ? 0 : lo;
    m.image_hi = hi;
    if (m.text != nullptr) m.build_id = ExtractBuildId(info);
    return m;
}

int PhdrCb(dl_phdr_info* info, size_t, void* data) {
    Ctx* ctx = static_cast<Ctx*>(data);
    ModuleView m = BuildView(info);

    if (ctx->list) {
        ctx->list->push_back(m);
    }

    if (ctx->addr) {
        bool inside = false;
        for (int i = 0; i < info->dlpi_phnum; ++i) {
            const ElfW(Phdr)& ph = info->dlpi_phdr[i];
            if (ph.p_type != PT_LOAD) continue;
            uintptr_t s = static_cast<uintptr_t>(info->dlpi_addr + ph.p_vaddr);
            uintptr_t e = s + static_cast<uintptr_t>(ph.p_memsz);
            uintptr_t a = reinterpret_cast<uintptr_t>(ctx->addr);
            if (a >= s && a < e) { inside = true; break; }
        }
        if (inside && !ctx->matched) {
            ctx->matched = true;
            if (ctx->out) *ctx->out = m;
            return 1;
        }
    }

    if (ctx->needle) {
        if (m.name == ctx->needle && !ctx->matched) {
            ctx->matched = true;
            if (ctx->out) *ctx->out = m;
            return 1;
        }
    }
    return 0;
}

}  // namespace

bool FindModuleByAddress(uintptr_t addr, ModuleView& out) {
    Ctx ctx;
    ctx.addr = reinterpret_cast<const void*>(addr);
    ctx.out = &out;
    dl_iterate_phdr(PhdrCb, &ctx);
    return ctx.matched;
}

bool FindModuleByName(const std::string& needle, ModuleView& out) {
    Ctx ctx;
    ctx.needle = needle.c_str();
    ctx.out = &out;
    dl_iterate_phdr(PhdrCb, &ctx);
    return ctx.matched;
}

std::vector<ModuleView> ListModules() {
    std::vector<ModuleView> v;
    Ctx ctx;
    ctx.list = &v;
    dl_iterate_phdr(PhdrCb, &ctx);
    return v;
}

bool RangeInText(const ModuleView& m, uintptr_t addr, size_t len) {
    if (!m.valid()) return false;
    uintptr_t s = reinterpret_cast<uintptr_t>(m.text);
    uintptr_t e = s + m.text_size;
    return addr >= s && addr + len <= e && addr + len >= addr;
}

bool AddrToRva(const ModuleView& m, uintptr_t addr, uint64_t& rva) {
    if (!m.valid()) return false;
    uintptr_t s = reinterpret_cast<uintptr_t>(m.text);
    uintptr_t e = s + m.text_size;
    if (addr < s || addr >= e) return false;
    rva = addr - m.base;  // RVA = vaddr，相对 load bias
    return true;
}

uintptr_t RvaToAddr(const ModuleView& m, uint64_t rva) {
    return static_cast<uintptr_t>(m.base + rva);
}

}  // namespace lp
