// test_anchor_real.cpp — 拿本机真实的原生 Linux hoi4 ELF 验证锚点解析。
// 用法：HOI4_BIN=/path/to/hoi4 ./test_anchor_real
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <string>
#include <vector>

#include "../src/anchor_cache.h"
#include "../src/anchor_scan.h"
#include "../src/elf_view.h"
#include "../src/fn_bounds.h"

using namespace lp;

int main() {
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
    if (fstat(fd, &st) != 0) {
        std::printf("FAIL: fstat\n");
        return 2;
    }
    void* map = mmap(nullptr, static_cast<size_t>(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
    if (map == MAP_FAILED) {
        std::printf("FAIL: mmap\n");
        return 2;
    }

    // 该 ELF 的 .text / .rodata 文件偏移 == 虚拟地址（PIE 恒等映射）。
    const uintptr_t base = reinterpret_cast<uintptr_t>(map);
    ModuleView m;
    m.path = path;
    m.name = "hoi4";
    m.base = base;
    m.text = reinterpret_cast<const uint8_t*>(base + 0x5171c0);
    m.text_size = 0x3177f1e;
    m.image_lo = base;
    m.image_hi = base + static_cast<uintptr_t>(st.st_size);

    struct Expect { const char* anchor; uint64_t rva; };
    const Expect expect[] = {
        {"country.calc_modifier", 0xd52280},
        {"countryHourlyUpdateOnlyChangeSafePrivateAndCache", 0x2102c40},
        {"adjacency.tick", 0x12bd990},
        {"Decision.UpdateTargetedDecisions", 0xee7350},
        {"country.daily_parallel", 0x20faba0},
        // 2026-12-27 新增（#1-#8 方向）
        {"ai lacks capital and still tries to solve supply", 0x7186c0u},
        {"AirSupplyRequested >= 0_fixed && \"Region Capacities setup incorrectly\"", 0x11e4ee0u},
        {"false && \"A scripted trigger uses the same name as a coded trigger.\"", 0x1335160u},
        {"Building template %s has a hard max level of %d, but terrain type %s has a max level of %d", 0x2501ed0u},
    };

    int fail = 0;
    for (const Expect& e : expect) {
        AnchorResult r = ResolveAnchor(m, e.anchor);
        const bool ok = r.func != 0 && r.refs == 1 && r.func_rva == e.rva;
        std::printf("%s  %-52s rva=0x%llx (expect 0x%llx) refs=%zu\n",
                    ok ? "ok  " : "FAIL", e.anchor,
                    static_cast<unsigned long long>(r.func_rva),
                    static_cast<unsigned long long>(e.rva), r.refs);
        if (!ok) ++fail;
    }

    // 全量 27 条锚点的解析统计（不设期望值，只报告）。
    const auto t0 = std::chrono::steady_clock::now();
    std::vector<AnchorResult> all = ResolveAllAnchors(m);
    const auto t1 = std::chrono::steady_clock::now();
    std::printf("TIMING cold_resolve_ms=%lld\n",
                static_cast<long long>(
                    std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count()));
    int resolved = 0, unresolved = 0, multi = 0;
    for (const AnchorResult& a : all) {
        if (a.func && a.refs == 1) {
            ++resolved;
            std::printf("[all] resolved  %-52s rva=0x%llx\n", a.name.c_str(),
                        static_cast<unsigned long long>(a.func_rva));
        } else {
            if (a.refs > 1) ++multi; else ++unresolved;
            std::printf("[all] UNRESOLVED %-51s str=%d refs=%zu\n", a.name.c_str(),
                        a.str_addr ? 1 : 0, a.refs);
        }
    }
    std::printf("SUMMARY resolved=%d unresolved=%d multi-ref=%d total=%zu\n",
                resolved, unresolved, multi, all.size());

    // 磁盘缓存：冷解析写缓存，第二次应命中且结果一致。
    {
        const char* td = std::getenv("TMPDIR");
        const std::string cp = std::string(td && *td ? td : "/tmp") + "/hoi4pa_anchor_cache_test.tsv";
        ::unlink(cp.c_str());
        lp::SetAnchorCachePath(cp);
        const auto tc0 = std::chrono::steady_clock::now();
        std::vector<AnchorResult> c1 = ResolveAllAnchorsCached(m);
        const auto tc1 = std::chrono::steady_clock::now();
        std::printf("TIMING cached_cold_ms=%lld\n",
                    static_cast<long long>(
                        std::chrono::duration_cast<std::chrono::milliseconds>(tc1 - tc0).count()));
        size_t entries = 0;
        std::vector<AnchorResult> loaded = LoadAnchorCache(m, cp, &entries);
               std::vector<AnchorResult> c2 = ResolveAllAnchorsCached(m);
        int mismatch = 0;
        for (size_t i = 0; i < c1.size() && i < c2.size(); ++i) {
            if (c1[i].func != c2[i].func || c1[i].xref != c2[i].xref) ++mismatch;
        }
        std::printf("CACHE entries=%zu cold=%zu warm=%zu mismatch=%d\n",
                    entries, c1.size(), c2.size(), mismatch);
        if (entries != static_cast<size_t>(resolved) || mismatch) ++fail;
        ::unlink(cp.c_str());
    }

    // .eh_frame 函数边界：真实 FDE 数与锚点函数覆盖检查
    {
        std::vector<FuncRange> fns = CollectEhFrameRanges(path, base);
        std::printf("EHFRAME functions=%zu\n", fns.size());
        for (const Expect& e : expect) {
            const uintptr_t a = base + static_cast<uintptr_t>(e.rva);
            const int i = FindFuncRange(fns, a);
            if (i < 0) {
                std::printf("FAIL ehframe no range for %s rva=0x%llx\n", e.anchor,
                            static_cast<unsigned long long>(e.rva));
                ++fail;
            } else {
                std::printf("ok   ehframe %-40s [0x%llx,0x%llx) size=0x%llx\n", e.anchor,
                            static_cast<unsigned long long>(fns[i].start - base),
                            static_cast<unsigned long long>(fns[i].end - base),
                            static_cast<unsigned long long>(fns[i].end - fns[i].start));
            }
        }
        // FDE 起点校正：ai lacks capital... 的启发式入口 0x7186c0 落在 [0x717e30,0x71886b) 中部
        {
            const uintptr_t snapped = SnapToFuncStart(fns, base + 0x7186c0u);
            const bool ok = snapped == base + 0x717e30u;
            std::printf("%s snap 0x7186c0 -> 0x%llx (expect 0x717e30)\n",
                        ok ? "ok  " : "FAIL",
                        static_cast<unsigned long long>(snapped - base));
            if (!ok) ++fail;
        }
        if (fns.size() < 1000) {
            std::printf("FAIL ehframe too few functions\n");
            ++fail;
        }
    }

    munmap(map, static_cast<size_t>(st.st_size));
    ::close(fd);
    std::printf("%s (%d expected failures)\n",
                fail ? "ANCHOR TEST FAILED" : "ANCHOR TEST PASSED", fail);
    return fail ? 1 : 0;
}
