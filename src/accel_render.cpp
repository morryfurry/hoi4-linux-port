// accel_render.cpp — GLX 垂直同步接管 + 60 FPS 帧率治理。
#include "accel_render.h"

#include <dlfcn.h>
#include <time.h>

#include <atomic>
#include <cstring>

#include "hook_x64.h"
#include "proc_guard.h"

namespace lp {
namespace {

std::atomic<bool> g_enabled{false};
std::atomic<int> g_swap_interval{0};
std::atomic<int> g_fps_cap{60};
std::atomic<unsigned long long> g_frames{0};

using GetProcFn = void* (*)(const unsigned char*);
GetProcFn g_real_getproc_arb = nullptr;
GetProcFn g_real_getproc = nullptr;

// libGL 内联钩子：SDL/GLX 通过 dlopen+dlsym 拿 glXSwapBuffers，不走可执行文件的
// PLT，也不走 glXGetProcAddressARB，所以必须直接在 libGL 的函数入口打补丁。
Hook g_hk_swap, g_hk_ext, g_hk_mesa, g_hk_sgi;
Hook g_hk_swap_glx;

int (*g_fn_swap_interval_ext)(void*, unsigned long, int) = nullptr;
int (*g_fn_swap_interval_mesa)(unsigned int) = nullptr;
int (*g_fn_swap_interval_sgi)(int) = nullptr;
void (*g_fn_swap_buffers)(void*, unsigned long) = nullptr;

using SwapFn = void (*)(void*, unsigned long);
using SwapExtFn = int (*)(void*, unsigned long, int);
using SwapMesaFn = int (*)(unsigned int);
using SwapSgiFn = int (*)(int);

inline void Pacer() {
    const int cap = g_fps_cap.load(std::memory_order_relaxed);
    if (cap <= 0) return;
    const long long period = 1000000000LL / cap;
    static thread_local long long next = 0;
    const long long now = static_cast<long long>(NowNs());
    if (next == 0 || now - next > 4 * period) next = now;
    if (now < next) {
        struct timespec ts;
        const long long d = next - now;
        ts.tv_sec = d / 1000000000LL;
        ts.tv_nsec = d % 1000000000LL;
        nanosleep(&ts, nullptr);
        next += period;
    } else {
        next = now + period;
    }
}

inline void CountAndPace() {
    g_frames.fetch_add(1, std::memory_order_relaxed);
    Pacer();
}

// ---- libGL 内部 detour（与上面的 Wrap* 共用同一套计数/节拍）----
void DetourGlXSwapBuffers(void* dpy, unsigned long drawable) {
    SwapFn orig = reinterpret_cast<SwapFn>(g_hk_swap.tramp);
    if (orig) orig(dpy, drawable);
    CountAndPace();
}

void DetourGlXSwapBuffersGlx(void* dpy, unsigned long drawable) {
    SwapFn orig = reinterpret_cast<SwapFn>(g_hk_swap_glx.tramp);
    if (orig) orig(dpy, drawable);
    CountAndPace();
}

int DetourGlXSwapIntervalEXT(void* dpy, unsigned long drawable, int interval) {
    (void)interval;
    SwapExtFn orig = reinterpret_cast<SwapExtFn>(g_hk_ext.tramp);
    if (orig) return orig(dpy, drawable, g_swap_interval.load(std::memory_order_relaxed));
    return 0;
}

int DetourGlXSwapIntervalMESA(unsigned int interval) {
    (void)interval;
    SwapMesaFn orig = reinterpret_cast<SwapMesaFn>(g_hk_mesa.tramp);
    if (orig) return orig(static_cast<unsigned int>(g_swap_interval.load(std::memory_order_relaxed)));
    return 0;
}

int DetourGlXSwapIntervalSGI(int interval) {
    (void)interval;
    SwapSgiFn orig = reinterpret_cast<SwapSgiFn>(g_hk_sgi.tramp);
    if (orig) return orig(g_swap_interval.load(std::memory_order_relaxed));
    return 0;
}

void HookLibGl() {
    void* h = dlopen("libGL.so.1", RTLD_LAZY | RTLD_GLOBAL);
    if (!h) {
        LogLine("[render] dlopen libGL.so.1 failed: %s",
                dlerror() ? dlerror() : "(null)");
        return;
    }
    struct Item {
        const char* name;
        void* detour;
        Hook* hk;
    };
    Item items[] = {
        {"glXSwapBuffers", reinterpret_cast<void*>(&DetourGlXSwapBuffers), &g_hk_swap},
        {"glXSwapIntervalEXT", reinterpret_cast<void*>(&DetourGlXSwapIntervalEXT), &g_hk_ext},
        {"glXSwapIntervalMESA", reinterpret_cast<void*>(&DetourGlXSwapIntervalMESA), &g_hk_mesa},
        {"glXSwapIntervalSGI", reinterpret_cast<void*>(&DetourGlXSwapIntervalSGI), &g_hk_sgi},
    };
    int installed = 0;
    for (auto& it : items) {
        void* target = dlsym(h, it.name);
        if (!target) continue;
        const char* err = nullptr;
        if (InstallHook(target, it.detour, *it.hk, &err)) {
            ++installed;
        } else {
            LogLine("[render] inline hook %s failed: %s", it.name, err ? err : "(unknown)");
        }
    }
    LogLine("[render] libGL inline hooks installed=%d swap=%d", installed,
            g_hk_swap.installed ? 1 : 0);
    // glvnd：glXGetProcAddressARB("glXSwapBuffers") / SDL 的 dlsym 可能返回
    // libGLX.so.0 的分发层实现，同样在入口打补丁。
    void* hx = dlopen("libGLX.so.0", RTLD_LAZY | RTLD_GLOBAL);
    if (hx) {
        void* t = dlsym(hx, "glXSwapBuffers");
        const char* err = nullptr;
        if (t && InstallHook(t, reinterpret_cast<void*>(&DetourGlXSwapBuffersGlx),
                             g_hk_swap_glx, &err)) {
            LogLine("[render] libGLX inline hook glXSwapBuffers=%d", g_hk_swap_glx.installed ? 1 : 0);
        } else {
            LogLine("[render] libGLX hook failed: %s", t ? (err ? err : "(unknown)") : "no symbol");
        }
    } else {
        LogLine("[render] dlopen libGLX.so.0 failed");
    }
}

}  // namespace

bool RenderAccelEnabled() { return g_enabled.load(); }
unsigned long long RenderFrameCount() { return g_frames.load(std::memory_order_relaxed); }

}  // namespace lp

extern "C" {

// ---- GLX 扩展函数包装 ----
static int WrapSwapIntervalEXT(void* dpy, unsigned long drawable, int interval) {
    (void)interval;
    if (!lp::g_fn_swap_interval_ext) {
        if (!lp::g_real_getproc_arb) return 0;
        lp::g_fn_swap_interval_ext = reinterpret_cast<int (*)(void*, unsigned long, int)>(
            lp::g_real_getproc_arb(
                reinterpret_cast<const unsigned char*>("glXSwapIntervalEXT")));
    }
    if (!lp::g_fn_swap_interval_ext) return 0;
    return lp::g_fn_swap_interval_ext(dpy, drawable, lp::g_swap_interval.load());
}

static int WrapSwapIntervalMESA(unsigned int interval) {
    (void)interval;
    if (!lp::g_fn_swap_interval_mesa) {
        if (!lp::g_real_getproc_arb) return 0;
        lp::g_fn_swap_interval_mesa = reinterpret_cast<int (*)(unsigned int)>(
            lp::g_real_getproc_arb(
                reinterpret_cast<const unsigned char*>("glXSwapIntervalMESA")));
    }
    if (!lp::g_fn_swap_interval_mesa) return 0;
    return lp::g_fn_swap_interval_mesa(static_cast<unsigned int>(lp::g_swap_interval.load()));
}

static int WrapSwapIntervalSGI(int interval) {
    (void)interval;
    if (!lp::g_fn_swap_interval_sgi) {
        if (!lp::g_real_getproc_arb) return 0;
        lp::g_fn_swap_interval_sgi = reinterpret_cast<int (*)(int)>(
            lp::g_real_getproc_arb(
                reinterpret_cast<const unsigned char*>("glXSwapIntervalSGI")));
    }
    if (!lp::g_fn_swap_interval_sgi) return 0;
    return lp::g_fn_swap_interval_sgi(lp::g_swap_interval.load());
}

static void WrapSwapBuffers(void* dpy, unsigned long drawable) {
    if (lp::g_hk_swap.installed) {
        // 已经内联钩住 libGL 的 glXSwapBuffers，这里直接走 trampoline，只计一次数。
        reinterpret_cast<lp::SwapFn>(lp::g_hk_swap.tramp)(dpy, drawable);
        lp::CountAndPace();
        return;
    }
    if (!lp::g_fn_swap_buffers && lp::g_real_getproc_arb) {
        lp::g_fn_swap_buffers = reinterpret_cast<void (*)(void*, unsigned long)>(
            lp::g_real_getproc_arb(
                reinterpret_cast<const unsigned char*>("glXSwapBuffers")));
    }
    if (lp::g_fn_swap_buffers) lp::g_fn_swap_buffers(dpy, drawable);
    lp::CountAndPace();
}

static void* WrapGetProc(const unsigned char* name) {
    if (!lp::g_real_getproc_arb || !name) return nullptr;
    void* fn = lp::g_real_getproc_arb(name);
    if (!lp::g_enabled.load(std::memory_order_relaxed)) return fn;
    if (std::strcmp(reinterpret_cast<const char*>(name), "glXSwapIntervalEXT") == 0)
        return reinterpret_cast<void*>(&WrapSwapIntervalEXT);
    if (std::strcmp(reinterpret_cast<const char*>(name), "glXSwapIntervalMESA") == 0)
        return reinterpret_cast<void*>(&WrapSwapIntervalMESA);
    if (std::strcmp(reinterpret_cast<const char*>(name), "glXSwapIntervalSGI") == 0)
        return reinterpret_cast<void*>(&WrapSwapIntervalSGI);
    if (std::strcmp(reinterpret_cast<const char*>(name), "glXSwapBuffers") == 0)
        return reinterpret_cast<void*>(&WrapSwapBuffers);
    return fn;
}

// ---- 抢占 GLX 符号 ----
void* glXGetProcAddressARB(const unsigned char* name) {
    if (!lp::g_real_getproc_arb) {
        lp::g_real_getproc_arb =
            reinterpret_cast<lp::GetProcFn>(dlsym(RTLD_NEXT, "glXGetProcAddressARB"));
    }
    return WrapGetProc(name);
}

void* glXGetProcAddress(const unsigned char* name) {
    if (!lp::g_real_getproc) {
        lp::g_real_getproc =
            reinterpret_cast<lp::GetProcFn>(dlsym(RTLD_NEXT, "glXGetProcAddress"));
        if (!lp::g_real_getproc) lp::g_real_getproc = lp::g_real_getproc_arb;
    }
    if (lp::g_real_getproc && (!lp::g_real_getproc_arb)) {
        lp::g_real_getproc_arb = lp::g_real_getproc;
    }
    return WrapGetProc(name);
}

}  // extern "C"

namespace lp {

void InitRenderAccel(const RenderAccelOptions& opt) {
    g_swap_interval.store(opt.swap_interval);
    g_fps_cap.store(opt.fps_cap);
    g_enabled.store(true);
    HookLibGl();
    LogLine("[render] swap_interval=%d fps_cap=%d", opt.swap_interval, opt.fps_cap);
}

}  // namespace lp
