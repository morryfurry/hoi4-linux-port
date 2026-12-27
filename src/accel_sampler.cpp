// accel_sampler.cpp
#include "accel_sampler.h"

#include <dlfcn.h>
#include <signal.h>
#include <sys/time.h>
#include <ucontext.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <map>
#include <numeric>
#include <unordered_map>
#include <string>
#include <vector>

namespace lp {
namespace {

constexpr size_t kMaxSamples = 1u << 20;  // 1M 个 RIP 样本（8 MiB）

uint64_t* g_rips = nullptr;          // 堆上分配，永不释放（信号处理程序要用）
std::atomic<uint32_t> g_idx{0};
std::atomic<bool> g_active{false};
// 主线程（引导线程）单独一份采样环：ITIMER_PROF 的 SIGPROF 会随机落到正在跑的
// 任意线程，主线程是 5 速对局里的关键路径（87% CPU），单独归并把 worker 噪声剥掉。
uint64_t* g_rips_main = nullptr;
std::atomic<uint32_t> g_idx_main{0};
std::atomic<uintptr_t> g_main_self{0};

static inline uintptr_t TlsSelf() {
    uintptr_t v;
    __asm__ volatile("movq %%fs:0x10, %0" : "=r"(v));
    return v;
}

void OnSigProf(int, siginfo_t*, void* uctx) {
    if (!g_active.load(std::memory_order_relaxed)) return;
    const auto* uc = static_cast<const ucontext_t*>(uctx);
    const uint64_t rip = static_cast<uint64_t>(uc->uc_mcontext.gregs[REG_RIP]);
    // 全部样本照旧进 g_rips（既有归并函数不改语义）；
    // 主线程的样本再单独记一份进 g_rips_main。
    const uint32_t i = g_idx.fetch_add(1, std::memory_order_relaxed);
    if (i < kMaxSamples) g_rips[i] = rip;
    if (TlsSelf() == g_main_self.load(std::memory_order_relaxed)) {
        const uint32_t j = g_idx_main.fetch_add(1, std::memory_order_relaxed);
        if (j < kMaxSamples) g_rips_main[j] = rip;
    }
}

}  // namespace

bool SamplerStart(int hz) {
    if (hz <= 0) return false;
    if (!g_rips) g_rips = new uint64_t[kMaxSamples];
    if (!g_rips_main) g_rips_main = new uint64_t[kMaxSamples];
    g_idx.store(0, std::memory_order_relaxed);
    g_idx_main.store(0, std::memory_order_relaxed);
    g_main_self.store(TlsSelf(), std::memory_order_relaxed);

    struct sigaction sa {};
    sa.sa_sigaction = OnSigProf;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGPROF, &sa, nullptr) != 0) return false;

    g_active.store(true, std::memory_order_release);
    struct itimerval it {};
    const long usec = 1000000L / hz;
    it.it_interval.tv_sec = usec / 1000000L;
    it.it_interval.tv_usec = usec % 1000000L;
    it.it_value = it.it_interval;
    if (setitimer(ITIMER_PROF, &it, nullptr) != 0) {
        g_active.store(false, std::memory_order_release);
        return false;
    }
    return true;
}

void SamplerStop() {
    g_active.store(false, std::memory_order_release);
    struct itimerval it {};
    setitimer(ITIMER_PROF, &it, nullptr);
}

void SamplerReset() {
    g_idx.store(0, std::memory_order_relaxed);
    g_idx_main.store(0, std::memory_order_relaxed);
}

uint64_t SamplerTotal() {
    return g_idx.load(std::memory_order_relaxed);
}

uint64_t SamplerMainTotal() {
    return g_idx_main.load(std::memory_order_relaxed);
}

std::vector<SampleBucket> SamplerAggregate(const std::vector<AnchorResult>& anchors) {
    const uint32_t total = static_cast<uint32_t>(
        std::min<uint64_t>(g_idx.load(std::memory_order_relaxed), kMaxSamples));
    std::vector<AnchorResult> fs;
    for (const AnchorResult& a : anchors) {
        if (a.func) fs.push_back(a);
    }
    std::sort(fs.begin(), fs.end(),
              [](const AnchorResult& x, const AnchorResult& y) { return x.func < y.func; });

    std::map<std::string, uint64_t> counts;
    uint64_t other = 0;
    for (uint32_t i = 0; i < total; ++i) {
        const uint64_t rip = g_rips[i];
        const auto it = std::upper_bound(
            fs.begin(), fs.end(), rip,
            [](uint64_t v, const AnchorResult& a) { return v < a.func; });
        if (it == fs.begin()) {
            ++other;
            continue;
        }
        const AnchorResult& a = *(it - 1);
        // 同一锚点函数区间：到下一个函数入口为止（含），但限制在 4 MiB 内防止一串函数合并。
        const uint64_t next = (it != fs.end()) ? it->func : (a.func + (4ull << 20));
        if (rip < next && rip - a.func < (4ull << 20)) {
            counts[a.name]++;
        } else {
            ++other;
        }
    }
    std::vector<SampleBucket> out;
    out.reserve(counts.size() + 1);
    for (const auto& kv : counts) out.push_back(SampleBucket{kv.first, kv.second});
    out.push_back(SampleBucket{"<other>", other});
    std::sort(out.begin(), out.end(),
              [](const SampleBucket& x, const SampleBucket& y) { return x.samples > y.samples; });
    return out;
}

std::vector<std::string> SamplerTop(const std::vector<AnchorResult>& anchors, int topn) {
    std::vector<std::string> lines;
    const auto buckets = SamplerAggregate(anchors);
    const uint64_t total = SamplerTotal();
    int n = 0;
    for (const SampleBucket& b : buckets) {
        if (n >= topn) break;
        const double pct = total ? (100.0 * static_cast<double>(b.samples) / total) : 0.0;
        char buf[320];
        std::snprintf(buf, sizeof buf, "[sample] %6.2f%% %8llu  %s", pct,
                      static_cast<unsigned long long>(b.samples), b.name.c_str());
        lines.emplace_back(buf);
        ++n;
    }
    return lines;
}

std::vector<std::string> SamplerTopModules(int topn) {
    std::vector<std::string> lines;
    const uint32_t total =
        static_cast<uint32_t>(std::min<uint64_t>(g_idx.load(std::memory_order_relaxed), kMaxSamples));
    if (total == 0 || topn <= 0) return lines;

    struct Range { uintptr_t lo, hi; std::string name; };
    std::vector<Range> ranges;
    {
        FILE* f = std::fopen("/proc/self/maps", "r");
        if (!f) return lines;
        char line[1024];
        while (std::fgets(line, sizeof line, f)) {
            unsigned long lo = 0, hi = 0;
            char perms[8] = {0};
            if (std::sscanf(line, "%lx-%lx %7s", &lo, &hi, perms) != 3) continue;
            if (perms[0] != 'r' || perms[2] != 'x') continue;  // 只看可执行段
            std::string path;
            const char* p = std::strchr(line, '/');
            if (p) {
                path = p;
                const size_t nl = path.find('\n');
                if (nl != std::string::npos) path.erase(nl);
            } else {
                path = "[anon]";
            }
            // 基名
            const size_t sl = path.rfind('/');
            std::string base = (sl == std::string::npos) ? path : path.substr(sl + 1);
            if (base.empty()) base = "[anon]";
            ranges.push_back(Range{static_cast<uintptr_t>(lo), static_cast<uintptr_t>(hi), base});
        }
        std::fclose(f);
    }
    if (ranges.empty()) return lines;

    std::map<std::string, uint64_t> counts;
    for (uint32_t i = 0; i < total; ++i) {
        const uintptr_t rip = static_cast<uintptr_t>(g_rips[i]);
        const char* name = "[unmapped]";
        for (const Range& r : ranges) {
            if (rip >= r.lo && rip < r.hi) { name = r.name.c_str(); break; }
        }
        counts[name]++;
    }
    std::vector<SampleBucket> buckets;
    for (const auto& kv : counts) buckets.push_back(SampleBucket{kv.first, kv.second});
    std::sort(buckets.begin(), buckets.end(),
              [](const SampleBucket& a, const SampleBucket& b) { return a.samples > b.samples; });
    int n = 0;
    for (const SampleBucket& b : buckets) {
        if (n >= topn) break;
        char buf[512];
        std::snprintf(buf, sizeof buf, "[sample-mod] %6.2f%% %8llu %s",
                      100.0 * static_cast<double>(b.samples) / static_cast<double>(total),
                      static_cast<unsigned long long>(b.samples), b.name.c_str());
        lines.emplace_back(buf);
        ++n;
    }
    return lines;
}

std::vector<std::string> SamplerTopRips(uintptr_t lo, uintptr_t hi, int topn) {
    std::vector<std::string> lines;
    const uint32_t total =
        static_cast<uint32_t>(std::min<uint64_t>(g_idx.load(std::memory_order_relaxed), kMaxSamples));
    if (total == 0 || topn <= 0 || hi <= lo) return lines;
    std::map<uintptr_t, uint64_t> counts;
    uint64_t inside = 0;
    for (uint32_t i = 0; i < total; ++i) {
        const uintptr_t rip = static_cast<uintptr_t>(g_rips[i]);
        if (rip >= lo && rip < hi) { counts[rip]++; inside++; }
    }
    if (inside == 0) return lines;
    std::vector<std::pair<uintptr_t, uint64_t>> v(counts.begin(), counts.end());
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    int n = 0;
    for (const auto& kv : v) {
        if (n >= topn) break;
        char buf[256];
        std::snprintf(buf, sizeof buf, "[sample-rip] %5.2f%% %6llu off=0x%llx (in-fn %.1f%%)",
                      100.0 * static_cast<double>(kv.second) / static_cast<double>(total),
                      static_cast<unsigned long long>(kv.second),
                      static_cast<unsigned long long>(kv.first - lo),
                      100.0 * static_cast<double>(kv.second) / static_cast<double>(inside));
        lines.emplace_back(buf);
        ++n;
    }
    return lines;
}

std::vector<std::string> SamplerTopForeign(const std::vector<FuncRange>& fns, int topn) {
    std::vector<std::string> lines;
    const uint32_t total =
        static_cast<uint32_t>(std::min<uint64_t>(g_idx.load(std::memory_order_relaxed), kMaxSamples));
    if (total == 0 || topn <= 0) return lines;
    const uintptr_t lo = fns.empty() ? 0 : fns.front().start;
    const uintptr_t hi = fns.empty() ? 0 : fns.back().end;

    std::map<std::string, uint64_t> counts;
    uint64_t foreign = 0;
    for (uint32_t i = 0; i < total; ++i) {
        const uintptr_t rip = static_cast<uintptr_t>(g_rips[i]);
        if (rip >= lo && rip < hi) continue;
        ++foreign;
        Dl_info info{};
        const int ok = dladdr(reinterpret_cast<void*>(rip), &info);
        const char* b = "?";
        if (ok && info.dli_fname) {
            const char* sl = std::strrchr(info.dli_fname, '/');
            b = sl ? sl + 1 : info.dli_fname;
        }
        if (ok && info.dli_sname) {
            counts[std::string(info.dli_sname) + " (" + b + ")"]++;
        } else if (ok && info.dli_fname) {
            counts[std::string("<") + b + "+off>"]++;
        } else {
            counts["<unknown>"]++;
        }
    }
    (void)foreign;
    std::vector<SampleBucket> buckets;
    for (const auto& kv : counts) buckets.push_back(SampleBucket{kv.first, kv.second});
    std::sort(buckets.begin(), buckets.end(),
              [](const SampleBucket& a, const SampleBucket& b) { return a.samples > b.samples; });
    int n = 0;
    for (const SampleBucket& b : buckets) {
        if (n >= topn) break;
        char buf[512];
        std::snprintf(buf, sizeof buf, "[sample-foreign] %6.2f%% %8llu %s",
                      100.0 * static_cast<double>(b.samples) / static_cast<double>(total),
                      static_cast<unsigned long long>(b.samples), b.name.c_str());
        lines.emplace_back(buf);
        ++n;
    }
    return lines;
}

static std::vector<std::string> TopFunctionsFrom(const uint64_t* rips, uint32_t total,
                                                 const std::vector<FuncRange>& fns,
                                                 const std::vector<AnchorResult>& anchors,
                                                 uintptr_t load_base, int topn, const char* tag) {
    std::vector<std::string> lines;
    if (fns.empty() || total == 0 || topn <= 0) return lines;

    std::vector<uint64_t> counts(fns.size(), 0);
    uint64_t other_module = 0, gap = 0;
    const uintptr_t lo = fns.front().start;
    const uintptr_t hi = fns.back().end;
    for (uint32_t i = 0; i < total; ++i) {
        const uintptr_t rip = static_cast<uintptr_t>(rips[i]);
        if (rip < lo || rip >= hi) {
            ++other_module;   // 落在 hoi4 FDE 覆盖范围之外：别的模块（libc/libsteam/GL）
            continue;
        }
        const int idx = FindFuncRange(fns, rip);
        if (idx < 0) {
            ++gap;            // 在 hoi4 代码范围内但不在任何 FDE 区间（无 CFI 的函数段等）
        } else {
            ++counts[static_cast<size_t>(idx)];
        }
    }

    std::unordered_map<uintptr_t, const char*> anchor_of;
    for (const AnchorResult& a : anchors) {
        if (a.func) anchor_of[reinterpret_cast<uintptr_t>(a.func)] = a.name.c_str();
    }

    std::vector<size_t> idxs(fns.size());
    std::iota(idxs.begin(), idxs.end(), 0);
    const size_t n = std::min<size_t>(static_cast<size_t>(topn), idxs.size());
    std::partial_sort(idxs.begin(), idxs.begin() + n, idxs.end(),
                      [&](size_t a, size_t b) { return counts[a] > counts[b]; });

    for (size_t k = 0; k < n; ++k) {
        const size_t i = idxs[k];
        if (counts[i] == 0) break;
        const double pct = 100.0 * static_cast<double>(counts[i]) / static_cast<double>(total);
        const auto it = anchor_of.find(fns[i].start);
        const char* name = it == anchor_of.end() ? "-" : it->second;
        char buf[360];
        std::snprintf(buf, sizeof buf, "%s %6.2f%% %8llu rva=0x%llx size=0x%llx %s",
                      tag, pct, static_cast<unsigned long long>(counts[i]),
                      static_cast<unsigned long long>(fns[i].start - load_base),
                      static_cast<unsigned long long>(fns[i].end - fns[i].start), name);
        lines.emplace_back(buf);
    }
    if (gap) {
        const double pct = 100.0 * static_cast<double>(gap) / static_cast<double>(total);
        char buf[200];
        std::snprintf(buf, sizeof buf, "%s %6.2f%% %8llu <gap-in-module>", tag, pct,
                      static_cast<unsigned long long>(gap));
        lines.emplace_back(buf);
    }
    if (other_module) {
        const double pct = 100.0 * static_cast<double>(other_module) / static_cast<double>(total);
        char buf[200];
        std::snprintf(buf, sizeof buf, "%s %6.2f%% %8llu <other-module>", tag, pct,
                      static_cast<unsigned long long>(other_module));
        lines.emplace_back(buf);
    }
    return lines;
}

std::vector<std::string> SamplerTopFunctions(const std::vector<FuncRange>& fns,
                                             const std::vector<AnchorResult>& anchors,
                                             uintptr_t load_base, int topn) {
    const uint32_t total =
        static_cast<uint32_t>(std::min<uint64_t>(g_idx.load(std::memory_order_relaxed), kMaxSamples));
    return TopFunctionsFrom(g_rips, total, fns, anchors, load_base, topn, "[sample-fn]");
}

std::vector<std::string> SamplerTopFunctionsMain(const std::vector<FuncRange>& fns,
                                                 const std::vector<AnchorResult>& anchors,
                                                 uintptr_t load_base, int topn) {
    const uint32_t total =
        static_cast<uint32_t>(std::min<uint64_t>(g_idx_main.load(std::memory_order_relaxed), kMaxSamples));
    return TopFunctionsFrom(g_rips_main, total, fns, anchors, load_base, topn, "[sample-main-fn]");
}

}  // namespace lp
