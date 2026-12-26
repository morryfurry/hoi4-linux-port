// anchor_explore.cpp — 在真实原生 Linux hoi4 ELF 上试锚点字符串：
// 输出 是否唯一命中 / 引用数 / 推到函数入口的 RVA / 入口前 8 字节。
// 用法：./anchor_explore "字符串A" "字符串B" ...  或  ./anchor_explore -f list.txt
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "../src/anchor_scan.h"
#include "../src/elf_view.h"

using namespace lp;

static std::string Hex8(const uint8_t* p) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02x %02x %02x %02x %02x %02x %02x %02x",
                  p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
    return buf;
}

int main(int argc, char** argv) {
    const char* env = std::getenv("HOI4_BIN");
    const std::string path = (env && env[0])
        ? std::string(env)
        : std::string(std::getenv("HOME")) +
              "/.steam/steam/steamapps/common/Hearts of Iron IV/hoi4";
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        std::printf("FAIL: cannot open %s\n", path.c_str());
        return 2;
    }
    struct stat st{};
    if (fstat(fd, &st) != 0) { std::printf("FAIL: fstat\n"); return 2; }
    void* map = mmap(nullptr, static_cast<size_t>(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
    if (map == MAP_FAILED) { std::printf("FAIL: mmap\n"); return 2; }

    const uintptr_t base = reinterpret_cast<uintptr_t>(map);
    ModuleView m;
    m.path = path;
    m.name = "hoi4";
    m.base = base;
    m.text = reinterpret_cast<const uint8_t*>(base + 0x5171c0);
    m.text_size = 0x3177f1e;
    m.image_lo = base;
    m.image_hi = base + static_cast<uintptr_t>(st.st_size);

    std::vector<std::string> names;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            std::ifstream in(argv[++i]);
            std::string line;
            while (std::getline(in, line)) {
                if (!line.empty()) names.push_back(line);
            }
        } else {
            names.push_back(argv[i]);
        }
    }
    if (names.empty()) {
        std::printf("usage: anchor_explore [-f list.txt] \"str\" ...\n");
        return 1;
    }

    std::vector<AnchorResult> results;
    if (names.size() == 1 && names[0] == "--all") {
        results = ResolveAllAnchors(m);
    } else {
        for (const std::string& s : names) results.push_back(ResolveAnchor(m, s));
    }
    for (const AnchorResult& r : results) {
        const unsigned long long xref_rva = r.xref ? (r.xref - base) : 0ull;
        if (r.func != 0) {
            const uint8_t* p = reinterpret_cast<const uint8_t*>(r.func);
            std::printf("OK   refs=%zu xref=0x%llx rva=0x%llx  %s  |  %s\n",
                        r.refs, xref_rva, static_cast<unsigned long long>(r.func_rva),
                        r.name.c_str(), Hex8(p).c_str());
        } else {
            std::printf("MISS refs=%zu  %s\n", r.refs, r.name.c_str());
        }
    }
    return 0;
}
