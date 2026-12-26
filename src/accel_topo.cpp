// accel_topo.cpp — 拓扑识别 + 亲和 + pthread_create 拦截。
#include "accel_topo.h"

#include <dlfcn.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "proc_guard.h"

namespace lp {
namespace {

cpu_set_t g_mask;
bool g_mask_ready = false;
bool g_pin_current = false;
bool g_hook_pthread = false;

bool ReadInt(const std::string& path, long& out) {
    std::ifstream f(path);
    if (!f) return false;
    long v = 0;
    if (!(f >> v)) return false;
    out = v;
    return true;
}

std::string ReadStr(const std::string& path) {
    std::ifstream f(path);
    std::string s;
    if (!f) return s;
    std::getline(f, s);
    return s;
}

struct CpuInfo {
    int id = 0;
    int core = 0;
    int pkg = 0;
    int capacity = 0;
};

}  // namespace

void ApplyTopologyToCurrentThread() {
    if (!g_mask_ready) return;
    sched_setaffinity(0, sizeof(cpu_set_t), &g_mask);
}

TopologySummary InitTopology(bool enable_pin, bool hook_pthread) {
    TopologySummary sum;
    const long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
    if (ncpu <= 0) return sum;
    sum.cpus = static_cast<int>(ncpu < CPU_SETSIZE ? ncpu : CPU_SETSIZE);

    std::vector<CpuInfo> cpus;
    for (int c = 0; c < sum.cpus; ++c) {
        CpuInfo ci;
        ci.id = c;
        long v = 0;
        if (ReadInt("/sys/devices/system/cpu/cpu" + std::to_string(c) + "/topology/core_id", v))
            ci.core = static_cast<int>(v);
        if (ReadInt("/sys/devices/system/cpu/cpu" + std::to_string(c) +
                        "/topology/physical_package_id",
                    v))
            ci.pkg = static_cast<int>(v);
        if (!ReadInt("/sys/devices/system/cpu/cpu" + std::to_string(c) + "/cpu_capacity", v))
            ci.capacity = 1024;
        else
            ci.capacity = static_cast<int>(v);
        cpus.push_back(ci);
    }

    // 物理核去重（pkg, core）；每核选容量最高的逻辑核
    std::map<std::pair<int, int>, CpuInfo> best;
    std::set<int> caps;
    for (const CpuInfo& ci : cpus) {
        caps.insert(ci.capacity);
        auto key = std::make_pair(ci.pkg, ci.core);
        auto it = best.find(key);
        if (it == best.end() || ci.capacity > it->second.capacity) best[key] = ci;
    }
    sum.physical_cores = static_cast<int>(best.size());
    sum.smt = sum.physical_cores < sum.cpus;
    sum.hybrid = caps.size() > 1;

    CPU_ZERO(&g_mask);
    for (const auto& kv : best) CPU_SET(kv.second.id, &g_mask);
    sum.selected = static_cast<int>(best.size());
    g_mask_ready = sum.selected > 0;

    if (g_mask_ready && enable_pin) {
        g_pin_current = true;
        sched_setaffinity(0, sizeof(cpu_set_t), &g_mask);
    }
    if (g_mask_ready && hook_pthread) g_hook_pthread = true;

    LogLine("[topo] cpus=%d physical=%d smt=%d hybrid=%d selected=%d pin=%d phook=%d",
            sum.cpus, sum.physical_cores, sum.smt ? 1 : 0, sum.hybrid ? 1 : 0, sum.selected,
            g_pin_current ? 1 : 0, g_hook_pthread ? 1 : 0);
    return sum;
}

namespace {

struct PthreadStartArg {
    void* (*fn)(void*);
    void* arg;
};

void* ThreadStartThunk(void* p) {
    auto* a = static_cast<PthreadStartArg*>(p);
    void* (*fn)(void*) = a->fn;
    void* arg = a->arg;
    std::free(a);
    ApplyTopologyToCurrentThread();
    return fn(arg);
}

using PthreadCreateFn = int (*)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);
PthreadCreateFn g_real_pthread_create = nullptr;

}  // namespace

}  // namespace lp

// 符号名必须裸 C 链接，才能抢占 hoi4 的 pthread_create 导入。
extern "C" int pthread_create(pthread_t* t, const pthread_attr_t* attr, void* (*fn)(void*),
                              void* arg) {
    if (!lp::g_real_pthread_create) {
        lp::g_real_pthread_create =
            reinterpret_cast<lp::PthreadCreateFn>(dlsym(RTLD_NEXT, "pthread_create"));
        if (!lp::g_real_pthread_create) return 1;
    }
    if (!lp::g_hook_pthread || !lp::g_mask_ready) {
        return lp::g_real_pthread_create(t, attr, fn, arg);
    }
    auto* a = static_cast<lp::PthreadStartArg*>(std::malloc(sizeof(lp::PthreadStartArg)));
    if (!a) return lp::g_real_pthread_create(t, attr, fn, arg);
    a->fn = fn;
    a->arg = arg;
    const int rc = lp::g_real_pthread_create(t, attr, &lp::ThreadStartThunk, a);
    if (rc != 0) std::free(a);
    return rc;
}
