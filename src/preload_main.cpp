// preload_main.cpp — LD_PRELOAD 入口（替代 version.dll 代理加载器）。
// 流程：读 ini → 宿主判定（/proc/self/exe basename==hoi4）→ 模块诊断 →
//       按签名表安装钩子。宿主不匹配时静默退出，不干扰其他进程。
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "accel_asyncsave.h"
#include "accel_asset.h"
#include "accel_jit.h"
#include "accel_sched.h"
#include "accel_math.h"
#include "accel_yield.h"
#include "accel_sim.h"
#include "accel_mp.h"
#include "accel_probe.h"
#include "accel_malloc.h"
#include "accel_prefetch.h"
#include "accel_render.h"
#include "accel_sampler.h"
#include "accel_spin.h"
#include "accel_threadpool.h"
#include "accel_topo.h"
#include "accel_vfs.h"
#include "accel_zlib.h"
#include "anchor_cache.h"
#include "anchor_scan.h"
#include "demo_count.h"
#include "elf_view.h"
#include "fn_bounds.h"
#include "hook_x64.h"
#include "port_hooks.h"
#include "proc_guard.h"

namespace lp {

namespace {

uint64_t g_demo_counter = 0;

IniFile g_ini;
bool g_ini_loaded = false;

int EnvInt(const char* name, int def) {
    const char* v = std::getenv(name);
    if (v && v[0]) return std::atoi(v);
    if (g_ini_loaded) {
        const std::string vs = g_ini.Get("accel", name, "");
        if (!vs.empty()) return std::atoi(vs.c_str());
    }
    return def;
}

std::string ExeDir() {
    char buf[4096];
    const ssize_t n = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return {};
    buf[n] = '\0';
    std::string s(buf);
    const size_t pos = s.rfind('/');
    return pos == std::string::npos ? std::string(".") : s.substr(0, pos);
}

void InitAccel() {
    if (EnvInt("HOI4PA_ACCEL", 1) == 0) {
        LogLine("[accel] master switch off (HOI4PA_ACCEL=0)");
        return;
    }
    if (EnvInt("HOI4PA_ACCEL_MALLOC", 1) != 0) {
        AllocTuneOptions o;
        o.arena_max = EnvInt("HOI4PA_ARENA_MAX", 4);
        ApplyAllocTune(o);
    }
    if (EnvInt("HOI4PA_ACCEL_TOPO", 0) != 0) {
        const TopologySummary ts = InitTopology(true, true);
        LogLine("[accel] topo cpus=%d phys=%d smt=%d hybrid=%d selected=%d", ts.cpus,
                ts.physical_cores, ts.smt ? 1 : 0, ts.hybrid ? 1 : 0, ts.selected);
    }
    InitVfsCache(EnvInt("HOI4PA_ACCEL_VFS", 1) != 0, EnvInt("HOI4PA_VFS_TTL_MS", 1000));
    if (EnvInt("HOI4PA_ACCEL_RENDER", 1) != 0) {
        RenderAccelOptions r;
        r.swap_interval = EnvInt("HOI4PA_SWAP_INTERVAL", 0);
        r.fps_cap = EnvInt("HOI4PA_FPS_CAP", 60);
        InitRenderAccel(r);
        if (EnvInt("HOI4PA_FPS_LOG", 1) != 0) {
            const int sec = EnvInt("HOI4PA_FPS_DUMP_SEC", 5);
            std::thread([sec] {
                const int period = sec > 0 ? sec : 5;
                unsigned long long prev = RenderFrameCount();
                const long long t0 = static_cast<long long>(NowNs());
                long long tprev = t0;
                for (;;) {
                    std::this_thread::sleep_for(std::chrono::seconds(period));
                    const unsigned long long cur = RenderFrameCount();
                    const long long now = static_cast<long long>(NowNs());
                    const double dt = (now - tprev) / 1e9;
                    const double fps = dt > 0 ? (cur - prev) / dt : 0.0;
                    LogLine("[fps] frames=%llu delta=%llu avg=%.1f", cur, cur - prev, fps);
                    prev = cur;
                    tprev = now;
                }
            }).detach();
        }
    }
    if (EnvInt("HOI4PA_ACCEL_ZLIB", 1) != 0) {
        ZlibBridgeOptions z;
        z.hash = EnvInt("HOI4PA_ZLIB_HASH", 1) != 0;
        z.stream = EnvInt("HOI4PA_ZLIB_STREAM", 1) != 0;
        const int hooked = InitZlibBridge(z);
        LogLine("[accel] zlib bridge hooked=%d libzng=%d", hooked, ZlibNgLoaded() ? 1 : 0);
        if (EnvInt("HOI4PA_ZLIB_HITS", 0) != 0) {
            const int sec = EnvInt("HOI4PA_ZLIB_HITS_SEC", 10);
            std::thread([sec] {
                const int period = sec > 0 ? sec : 10;
                for (;;) {
                    std::this_thread::sleep_for(std::chrono::seconds(period));
                    ZlibBridgeDumpHits();
                }
            }).detach();
            LogLine("[zlibhits] dump thread every %ds", sec > 0 ? sec : 10);
        }
    }
    if (EnvInt("HOI4PA_ACCEL_ASYNC_SAVE", 1) != 0) {
        AsyncSaveOptions a;
        a.enable = true;
        InitAsyncSave(a);
    }
    if (EnvInt("HOI4PA_ACCEL_PREFETCH", 0) != 0) {
        const PrefetchSummary ps = PrefetchTree(ExeDir(), EnvInt("HOI4PA_PREFETCH_MAX_FILES", 20000));
        LogLine("[accel] prefetch files=%d bytes=%llu", ps.files,
                static_cast<unsigned long long>(ps.bytes));
    }
    // #1–#8 / #9–#17 剩余内核（sim/jit/sched/asset）：JIT 编译一段表达式做就绪自检。
    if (EnvInt("HOI4PA_ACCEL_KERNELS", 1) != 0) {
        TriggerJit jit;
        std::string jerr;
        const std::vector<JitInstr> prog = {{JitOp::PushImm, 7}, {JitOp::LoadArg, 0},
                                            {JitOp::Add, 0}, {JitOp::Ret, 0}};
        const bool jok = jit.Build(prog, &jerr);
        const int64_t args[1] = {5};
        const int64_t r = jok ? jit.Eval(args) : 0;
        LogLine("[kernels] sim=1 jit=%d eval=%lld waitpkg=%d asset=1",
                jok ? 1 : 0, static_cast<long long>(r), CpuHasWaitpkg() ? 1 : 0);
    }
    // #2 sqrt/trig 缓存：LD_PRELOAD 抢占 libm 符号（位精确，未命中回退 dlsym RTLD_NEXT）。
    if (EnvInt("HOI4PA_ACCEL_YIELD", 0) != 0) {
        YieldAccelOptions yo;
        yo.enable = true;
        yo.spin_pauses = EnvInt("HOI4PA_YIELD_SPIN", 64);
        yo.yield_every = EnvInt("HOI4PA_YIELD_EVERY", 16);
        yo.sleep_us = EnvInt("HOI4PA_YIELD_SLEEP_US", 0);
        InitYieldAccel(yo);
        const int ydump = EnvInt("HOI4PA_YIELD_DUMP_SEC", 10);
        if (ydump > 0) {
            std::thread([ydump] {
                for (;;) {
                    std::this_thread::sleep_for(std::chrono::seconds(ydump));
                    YieldAccelDump();
                }
            }).detach();
        }
    }
    if (EnvInt("HOI4PA_ACCEL_MATH", 1) != 0) {
        MathAccelOptions mo;
        mo.enable = true;
        mo.cache_sqrt = EnvInt("HOI4PA_MATH_SQRT", 1) != 0;
        mo.cache_trig = EnvInt("HOI4PA_MATH_TRIG", 1) != 0;
        mo.cache_exp = EnvInt("HOI4PA_MATH_EXP", 1) != 0;
        mo.cache_log = EnvInt("HOI4PA_MATH_LOG", 1) != 0;
        InitMathAccel(mo);
        const int math_dump_sec = EnvInt("HOI4PA_MATH_DUMP_SEC", 10);
        if (math_dump_sec > 0) {
            std::thread([math_dump_sec] {
                for (;;) {
                    std::this_thread::sleep_for(std::chrono::seconds(math_dump_sec));
                    MathAccelDump();
                }
            }).detach();
        }
    }
}

void InitPlatform() {
    const std::string libdir = SelfLibDir();
    const char* env_ini = std::getenv("HOI4PA_INI");
    const std::string ini_path =
        (env_ini && env_ini[0]) ? std::string(env_ini) : libdir + "/hoi4_perf_accel.ini";

    IniFile ini;
    ini.Load(ini_path);
    g_ini = ini;
    g_ini_loaded = true;
    if (std::atoi(ini.Get("general", "enabled", "1").c_str()) == 0) return;

    const std::string host = ini.Get("general", "host", "hoi4");
    if (!IsHostProcess(host)) return;

    std::string log_path;
    if (ini.GetInt("linux", "log", 1)) {
        log_path = ini.Get("linux", "log_path", libdir + "/hoi4_perf_accel_linux.log");
    }
    LogInit(log_path);

    LogLine("[init] version=linux-port-0.1 pid=%d tid=%d epoch_ns=%llu",
            static_cast<int>(getpid()), CurrentTid(),
            static_cast<unsigned long long>(NowNs()));

    InitAccel();

    const std::string self = SelfExeName();
    ModuleView mv;
    if (!FindModuleByName(self, mv) || !mv.valid()) {
        LogLine("[init] module view failed for exe=%s", self.c_str());
        return;
    }
    uintptr_t text_addr = reinterpret_cast<uintptr_t>(mv.text);
    LogLine("[init] exe=%s base=0x%llx text=0x%llx size=0x%zx build_id=%s",
            self.c_str(),
            static_cast<unsigned long long>(mv.base),
            static_cast<unsigned long long>(text_addr),
            mv.text_size,
            mv.build_id.empty() ? "(none)" : mv.build_id.c_str());

    // 锚点解析：字符串 → 唯一 xref → 函数入口（与原项目 ResolveUniqueStringFn 同构）。
    std::vector<AnchorResult> anchors = ResolveAllAnchorsCached(mv);
    // 用 .eh_frame 真实 FDE 起点校正入口（回溯启发式可能落到函数中部）。
    std::vector<FuncRange> eh_fns;
    if (EnvInt("HOI4PA_ANCHOR_EHFRAME", 1) != 0) {
        eh_fns = CollectEhFrameRanges(mv.path, mv.base);
        int snapped = 0;
        for (AnchorResult& a : anchors) {
            if (!a.func) continue;
            const uintptr_t st = SnapToFuncStart(eh_fns, a.func);
            if (st != a.func) {
                a.func = st;
                if (mv.base) a.func_rva = static_cast<uint64_t>(st - mv.base);
                ++snapped;
            }
        }
        LogLine("[anchor] ehframe fns=%zu snapped=%d", eh_fns.size(), snapped);
    }
    int resolved = 0;
    for (const AnchorResult& a : anchors) {
        if (a.func && a.refs == 1) {
            ++resolved;
            LogLine("[anchor] %-52s xref=0x%llx func=0x%llx rva=0x%llx",
                    a.name.c_str(), static_cast<unsigned long long>(a.xref),
                    static_cast<unsigned long long>(a.func),
                    static_cast<unsigned long long>(a.func_rva));
        } else {
            LogLine("[anchor] %-52s UNRESOLVED (str=%d refs=%zu)",
                    a.name.c_str(), a.str_addr ? 1 : 0, a.refs);
        }
    }
    LogLine("[anchor] resolved=%d total=%zu", resolved, anchors.size());

    // #9 自旋让出：把任务队列空表 `pause` 自旋环（0x36728bd / 0x36728f6）改成
    // 空表即 sched_yield（syscall 24）后回环；不改变语义，只让出 CPU。
    if (EnvInt("HOI4PA_ACCEL_SPINYIELD", 1) != 0) {
        SpinYieldOptions so;
        so.enable = true;
        so.sleep_us = EnvInt("HOI4PA_SPIN_SLEEP_US", 0);
        const SpinYieldResult sr = InstallSpinYield(mv.text, mv.text_size, so);
        LogLine("[spin] sites=%d failed=%d", sr.patched, sr.failed);
    }
    // 实验：剥离 per-lane 统计计数器的 lock 前缀（默认关）。
    if (EnvInt("HOI4PA_LOCKSTRIP", 0) != 0) {
        const LockStripResult lr = InstallLockStrip(mv.text, mv.text_size);
        LogLine("[lockstrip] sites=%d failed=%d", lr.patched, lr.failed);
    }
    if (std::getenv("HOI4PA_RESOLVE_ONLY") && std::getenv("HOI4PA_RESOLVE_ONLY")[0] == '1') {
        LogLine("[init] HOI4PA_RESOLVE_ONLY=1 : skipping hook install");
        return;
    }

    // 可选探针：HOI4PA_PROBE=1 给锚点函数装透传计数桩（默认全选，可用 HOI4PA_PROBE_ANCHORS 限定）。
    if (EnvInt("HOI4PA_PROBE", 0) != 0) {
        const char* plist = std::getenv("HOI4PA_PROBE_ANCHORS");
        const std::vector<std::string> names =
            ProbeSelectAnchors(plist && *plist ? plist : "all");
        ProbeRegisterAnchors(anchors, names);
        ProbeStartDumpThread(EnvInt("HOI4PA_PROBE_DUMP_SEC", 10));
        LogLine("[probe] enabled anchors=%zu", names.size());
    }

    // SIGPROF 采样剖析：HOI4PA_SAMPLER_HZ>0 时启动（ITIMER_PROF 按 CPU 时间触发），
    // 每 HOI4PA_SAMPLER_DUMP_SEC 秒把 top 15 个锚点函数采样数写进日志。
    const int sampler_hz = EnvInt("HOI4PA_SAMPLER_HZ", 0);
    if (sampler_hz > 0) {
        if (SamplerStart(sampler_hz)) {
            LogLine("[sample] started hz=%d", sampler_hz);
            std::vector<FuncRange> fns = eh_fns;
            if (fns.empty() && EnvInt("HOI4PA_SAMPLER_FUNCS", 1) != 0) {
                fns = CollectEhFrameRanges(mv.path, mv.base);
                LogLine("[sample] eh_frame functions=%zu path=%s", fns.size(), mv.path.c_str());
            }
            const int dump_sec = EnvInt("HOI4PA_SAMPLER_DUMP_SEC", 10);
            const uintptr_t load_base = mv.base;
            std::thread([anchors, fns, load_base, dump_sec] {
                const int period = dump_sec > 0 ? dump_sec : 10;
                long long last_reset_ns = -1;
                for (;;) {
                    std::this_thread::sleep_for(std::chrono::seconds(period));
                    // 外部触发采样清零：touch $HOI4PA_SAMPLER_RESET_FILE，
                    // 下一次 dump 前把采样环清零，得到局部窗口（例如进入对局之后）的剖析。
                    {
                        const char* rf = std::getenv("HOI4PA_SAMPLER_RESET_FILE");
                        const char* rpath = (rf && *rf) ? rf : "/tmp/hoi4pa_sampler_reset";
                        struct stat rst;
                        if (stat(rpath, &rst) == 0) {
                            const long long mt =
                                static_cast<long long>(rst.st_mtim.tv_sec) * 1000000000LL +
                                static_cast<long long>(rst.st_mtim.tv_nsec);
                            if (mt != last_reset_ns) {
                                last_reset_ns = mt;
                                SamplerReset();
                                LogLine("[sample] reset mtime_ns=%lld", mt);
                            }
                        }
                    }
                    for (const std::string& line : SamplerTop(anchors, 15)) {
                        LogLine("%s", line.c_str());
                    }
                    for (const std::string& line : SamplerTopFunctions(fns, anchors, load_base, 15)) {
                        LogLine("%s", line.c_str());
                    }
                    LogLine("[sample-main] total=%llu all=%llu",
                            static_cast<unsigned long long>(SamplerMainTotal()),
                            static_cast<unsigned long long>(SamplerTotal()));
                    for (const std::string& line :
                         SamplerTopFunctionsMain(fns, anchors, load_base, 15)) {
                        LogLine("%s", line.c_str());
                    }
                    for (const std::string& line : SamplerTopModules(12)) {
                        LogLine("%s", line.c_str());
                    }
                    for (const std::string& line : SamplerTopForeign(fns, 15)) {
                        LogLine("%s", line.c_str());
                    }
                    // 对 top 3 的 exe 热点函数做 RIP 级展开
                    {
                        std::vector<const FuncRange*> hot;
                        for (const FuncRange& f : fns) {
                            const uintptr_t a = f.start;
                            (void)a;
                        }
                        // 直接按已知热点 RVA 做展开（有则展开，无则跳过）
                        const uint64_t kHots[] = {0x3672760ull, 0x346eb00ull, 0x36058b0ull};
                        for (uint64_t rva : kHots) {
                            const uintptr_t lo = load_base + rva;
                            // 用 fns 找该 rva 对应区间（区间起点即函数入口）
                            const FuncRange* hit = nullptr;
                            for (const FuncRange& f : fns) {
                                if (f.start == lo) { hit = &f; break; }
                            }
                            if (!hit) continue;
                            const auto lines2 = SamplerTopRips(hit->start, hit->end, 8);
                            if (lines2.empty()) continue;
                            LogLine("[sample-rip-fn] rva=0x%llx", static_cast<unsigned long long>(rva));
                            for (const std::string& l : lines2) LogLine("%s", l.c_str());
                        }
                    }
                    LogLine("[sample] total=%llu",
                            static_cast<unsigned long long>(SamplerTotal()));
                }
            }).detach();
        } else {
            LogLine("[sample] start failed hz=%d", sampler_hz);
        }
    }

    // #14 联机传档探针：MP 分片收发 5 个锚点的调用速率。
    if (EnvInt("HOI4PA_MP_PROBE", 0) != 0) {
        EnableMpProbe(anchors);
        MpStartDumpThread(EnvInt("HOI4PA_MP_DUMP_SEC", 10));
    }

    // #9 线程池上限：探针统计撞上限次数 + 把 cmp 0x40 改成 HOI4PA_TASK_THREAD_CAP（1..127）。
    if (EnvInt("HOI4PA_ACCEL_THREADPOOL", 0) != 0) {
        ThreadPoolOptions to;
        to.patch_cap = EnvInt("HOI4PA_TASK_THREAD_PATCH", 1) != 0;
        to.cap = EnvInt("HOI4PA_TASK_THREAD_CAP", 127);
        to.install_probe = EnvInt("HOI4PA_TASK_THREAD_PROBE", 1) != 0;
        const ThreadPoolResult tr = EnableThreadPool(mv, anchors, to);
        LogLine("[threadpool] patched=%d probe=%d old=%d new=%d note=%s",
                tr.patched ? 1 : 0, tr.probe_registered ? 1 : 0, tr.old_cap, tr.new_cap,
                tr.note.c_str());
    }

    // 可选演示：HOI4PA_DEMO_HOOK=1 时在 country.calc_modifier 上装一个透传计数桩，
    // 不改任何行为，只证明 锚点解析 → 打钩 → detour 被调用 这条链路在真实进程里跑通。
    void* demo_stub = nullptr;
    const char* demo_env = std::getenv("HOI4PA_DEMO_HOOK");
    if (demo_env && demo_env[0] == '1') {
        demo_stub = MakeCountDetour(&g_demo_counter);
        if (demo_stub) {
            HookSpec spec;
            spec.name = "demo.country_calc_modifier";
            spec.anchor = "country.calc_modifier";
            spec.detour = demo_stub;
            HookSpecs().push_back(spec);
            LogLine("[demo] counting hook registered anchor=country.calc_modifier stub=0x%llx",
                    static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(demo_stub)));
        }
    }

    std::vector<Hook> installed;
    const int n = ApplyHookSpecs(mv, installed);
    if (demo_stub) {
        for (const Hook& h : installed) {
            if (h.detour == demo_stub) {
                BindCountDetour(demo_stub, reinterpret_cast<void*>(h.tramp));
                LogLine("[demo] bound tramp=0x%llx",
                        static_cast<unsigned long long>(h.tramp));
            }
        }
        std::thread([] {
            for (;;) {
                std::this_thread::sleep_for(std::chrono::seconds(5));
                LogLine("[demo] country.calc_modifier calls=%llu",
                        static_cast<unsigned long long>(
                            __atomic_load_n(&g_demo_counter, __ATOMIC_RELAXED)));
            }
        }).detach();
    }
    ProbeBindInstalled(installed);
    LogLine("[init] hooks installed=%d registered=%zu", n, HookSpecs().size());
    if (n == 0 && HookSpecs().empty()) {
        LogLine("[init] 签名表为空：平台层就绪，需按原生 ELF 填充 HookSpec 后再启用加速钩子");
    }
    // 钩子对象需常驻，直到进程退出。
    static std::vector<Hook> g_keep;
    for (Hook& h : installed) g_keep.push_back(h);
}

}  // namespace

}  // namespace lp

__attribute__((constructor)) static void LpPreloadCtor() {
    lp::InitPlatform();
}
