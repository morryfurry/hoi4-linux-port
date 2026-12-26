// fn_bounds.cpp
#include "fn_bounds.h"

#include <elf.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <unordered_map>
#include <vector>

namespace lp {
namespace {

uint64_t ULeb(const uint8_t*& p, const uint8_t* end) {
    uint64_t v = 0;
    int shift = 0;
    while (p < end && shift < 64) {
        const uint8_t b = *p++;
        v |= static_cast<uint64_t>(b & 0x7f) << shift;
        if (!(b & 0x80)) break;
        shift += 7;
    }
    return v;
}

int64_t SLeb(const uint8_t*& p, const uint8_t* end) {
    int64_t v = 0;
    int shift = 0;
    uint8_t b = 0;
    while (p < end && shift < 64) {
        b = *p++;
        v |= static_cast<int64_t>(b & 0x7f) << shift;
        shift += 7;
        if (!(b & 0x80)) break;
    }
    if (shift < 64 && (b & 0x40)) v |= -(int64_t(1) << shift);
    return v;
}

struct Cie {
    uint8_t enc = 0;  // FDE pointer encoding
    bool has_z = false;
};

bool ReadEncoded(const uint8_t*& p, const uint8_t* end, uint8_t enc, uintptr_t field_vaddr,
                 uint64_t& out) {
    if (p >= end) return false;
    const uint8_t fmt = enc & 0x0f;
    const uint8_t app = enc & 0x70;
    int64_t raw = 0;
    switch (fmt) {
        case 0x00: {  // absptr 8 bytes
            if (p + 8 > end) return false;
            uint64_t v = 0;
            std::memcpy(&v, p, 8);
            p += 8;
            raw = static_cast<int64_t>(v);
            break;
        }
        case 0x03: {  // udata4
            if (p + 4 > end) return false;
            uint32_t v = 0;
            std::memcpy(&v, p, 4);
            p += 4;
            raw = v;
            break;
        }
        case 0x0b: {  // sdata4
            if (p + 4 > end) return false;
            int32_t v = 0;
            std::memcpy(&v, p, 4);
            p += 4;
            raw = v;
            break;
        }
        default:
            return false;
    }
    if (app == 0x10) {  // DW_EH_PE_pcrel
        out = static_cast<uint64_t>(static_cast<int64_t>(field_vaddr) + raw);
    } else if (app == 0x00) {  // absptr
        out = static_cast<uint64_t>(raw);
    } else {
        return false;  // datarel/textrel/funcrel 不支持
    }
    return true;
}

}  // namespace

std::vector<FuncRange> CollectEhFrameRanges(const std::string& elf_path, uintptr_t load_base) {
    std::vector<FuncRange> out;
    std::ifstream f(elf_path, std::ios::binary);
    if (!f) return out;
    f.seekg(0, std::ios::end);
    const std::streamoff fsize = f.tellg();
    if (fsize < static_cast<std::streamoff>(sizeof(Elf64_Ehdr))) return out;
    f.seekg(0, std::ios::beg);
    std::vector<uint8_t> file(static_cast<size_t>(fsize));
    if (!f.read(reinterpret_cast<char*>(file.data()), fsize)) return out;

    Elf64_Ehdr eh;
    std::memcpy(&eh, file.data(), sizeof eh);
    if (std::memcmp(eh.e_ident, ELFMAG, SELFMAG) != 0) return out;
    if (eh.e_ident[EI_CLASS] != ELFCLASS64) return out;

    // 找 .eh_frame 节
    const size_t shoff = static_cast<size_t>(eh.e_shoff);
    const size_t shentsize = eh.e_shentsize;
    const size_t shnum = eh.e_shnum;
    const size_t shstrndx = eh.e_shstrndx;
    if (shoff == 0 || shnum == 0 || shstrndx >= shnum) return out;
    if (shoff + shnum * shentsize > file.size()) return out;

    Elf64_Shdr strsh;
    std::memcpy(&strsh, file.data() + shoff + shstrndx * shentsize, sizeof strsh);
    std::vector<uint8_t> shstr(file.begin() + strsh.sh_offset,
                               file.begin() + strsh.sh_offset + strsh.sh_size);

    size_t eh_off = 0, eh_size = 0;
    uint64_t eh_addr = 0;
    bool found = false;
    for (size_t i = 0; i < shnum; ++i) {
        Elf64_Shdr sh;
        std::memcpy(&sh, file.data() + shoff + i * shentsize, sizeof sh);
        if (sh.sh_name < shstr.size()) {
            const char* nm = reinterpret_cast<const char*>(shstr.data() + sh.sh_name);
            if (std::strcmp(nm, ".eh_frame") == 0) {
                eh_off = sh.sh_offset;
                eh_size = sh.sh_size;
                eh_addr = sh.sh_addr;
                found = true;
                break;
            }
        }
    }
    if (!found || eh_off + eh_size > file.size() || eh_size == 0) return out;

    const uint8_t* data = file.data() + eh_off;
    const size_t size = eh_size;
    const uintptr_t section_runtime = load_base + static_cast<uintptr_t>(eh_addr);

    std::unordered_map<size_t, Cie> cies;
    size_t pos = 0;
    while (pos + 4 <= size) {
        const size_t hdr = pos;
        uint32_t len32 = 0;
        std::memcpy(&len32, data + pos, 4);
        pos += 4;
        if (len32 == 0) break;
        uint64_t len = len32;
        if (len32 == 0xFFFFFFFFu) {
            if (pos + 8 > size) break;
            std::memcpy(&len, data + pos, 8);
            pos += 8;
        }
        if (len == 0 || pos + len > size || pos + 4 > size) break;
        const size_t body = pos;
        const size_t next = body + static_cast<size_t>(len);
        uint32_t id = 0;
        std::memcpy(&id, data + body, 4);

        if (id == 0) {
            // CIE
            const uint8_t* p = data + body + 4;
            const uint8_t* e = data + next;
            if (p < e) {
                const uint8_t version = *p++;
                std::string aug;
                while (p < e && *p) aug.push_back(static_cast<char>(*p++));
                if (p < e) ++p;
                if (p < e) {
                    ULeb(p, e);  // code alignment
                    SLeb(p, e);  // data alignment
                    if (version == 1) {
                        if (p < e) ++p;
                    } else {
                        ULeb(p, e);
                    }
                    Cie c;
                    c.has_z = !aug.empty() && aug[0] == 'z';
                    if (c.has_z && p < e) {
                        const uint64_t alen = ULeb(p, e);
                        const uint8_t* aend = (p + alen <= e) ? p + alen : e;
                        // 按 augmentation 字符顺序解 aug data：L=1 字节，R=1 字节(FDE 编码)，
                        // P=1 字节编码 + 该编码对应指针宽度
                        for (size_t ai = 1; ai < aug.size() && p < aend; ++ai) {
                            const char ch = aug[ai];
                            if (ch == 'L') {
                                ++p;
                            } else if (ch == 'R') {
                                c.enc = *p++;
                            } else if (ch == 'P') {
                                const uint8_t penc = *p++;
                                const uint8_t fmt = penc & 0x0f;
                                if (fmt == 0x00) p += 8;
                                else if (fmt == 0x03 || fmt == 0x0b) p += 4;
                                else if (fmt == 0x04 || fmt == 0x0c) p += 8;
                            }
                        }
                        p = aend;
                    }
                    cies[hdr] = c;
                }
            }
        } else {
            const size_t cie_off = body - id;
            auto it = cies.find(cie_off);
            if (it != cies.end()) {
                const uint8_t* p = data + body + 4;
                const uint8_t* e = data + next;
                const uint8_t enc = it->second.enc;
                uint64_t start = 0, range = 0;
                const uintptr_t fld_vaddr = section_runtime + (p - data);
                if (ReadEncoded(p, e, enc, fld_vaddr, start)) {
                    const uintptr_t fld2 = section_runtime + (p - data);
                    // address_range：同样的宽度，但值本身不是 pcrel 偏移 → 去掉 pcrel 位再读
                    uint8_t range_enc = static_cast<uint8_t>(enc & 0x0f);
                    uint64_t r = 0;
                    if (ReadEncoded(p, e, range_enc, fld2, r)) {
                        range = r;
                    }
                }
                if (start && range) {
                    FuncRange fr;
                    fr.start = static_cast<uintptr_t>(start);
                    fr.end = fr.start + static_cast<size_t>(range);
                    out.push_back(fr);
                }
            }
        }
        pos = next;
    }

    std::sort(out.begin(), out.end(), [](const FuncRange& a, const FuncRange& b) {
        return a.start < b.start;
    });
    out.erase(std::unique(out.begin(), out.end(),
                          [](const FuncRange& a, const FuncRange& b) {
                              return a.start == b.start && a.end == b.end;
                          }),
              out.end());
    return out;
}

int FindFuncRange(const std::vector<FuncRange>& fns, uintptr_t addr) {
    if (fns.empty()) return -1;
    size_t lo = 0, hi = fns.size();
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        if (fns[mid].start <= addr) lo = mid + 1; else hi = mid;
    }
    if (lo == 0) return -1;
    const size_t i = lo - 1;
    if (addr >= fns[i].start && addr < fns[i].end) return static_cast<int>(i);
    return -1;
}

uintptr_t SnapToFuncStart(const std::vector<FuncRange>& fns, uintptr_t addr) {
    const int i = FindFuncRange(fns, addr);
    return i >= 0 ? fns[i].start : addr;
}

}  // namespace lp
