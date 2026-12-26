// accel_asyncsave.cpp — 存档文件 fsync/fdatasync 异步卸载到后台线程。
// 状态放在堆上（永不析构），避免进程退出时静态 cv/mutex 析构与等待中的工作线程互相卡死。
#include "accel_asyncsave.h"

#include <dlfcn.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

#include "proc_guard.h"

namespace lp {
namespace {

struct State {
    std::mutex mu;
    std::condition_variable cv;
    std::deque<int> q;
    bool stopping = false;
    bool started = false;
};

State& S() {
    static State* s = new State();
    return *s;
}

std::atomic<bool> g_enabled{false};
std::atomic<unsigned long long> g_queued{0};
std::atomic<unsigned long long> g_completed{0};
std::atomic<unsigned long long> g_failed{0};
std::atomic<long long> g_pending{0};

using FSyncFn = int (*)(int);
FSyncFn g_real_fsync = nullptr;
FSyncFn g_real_fdatasync = nullptr;

inline FSyncFn RealFSync() {
    if (!g_real_fsync) g_real_fsync = reinterpret_cast<FSyncFn>(dlsym(RTLD_NEXT, "fsync"));
    return g_real_fsync;
}
inline FSyncFn RealFdatasync() {
    if (!g_real_fdatasync) g_real_fdatasync = reinterpret_cast<FSyncFn>(dlsym(RTLD_NEXT, "fdatasync"));
    return g_real_fdatasync;
}

bool IsSaveFd(int fd) {
    char link[64];
    char path[1024];
    std::snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
    const ssize_t n = ::readlink(link, path, sizeof path - 1);
    if (n <= 0) return false;
    path[n] = '\0';
    if (std::strstr(path, "save games") || std::strstr(path, "/saves/")) return true;
    if (std::strstr(path, ".hoi4") || std::strstr(path, ".tmp")) return true;
    return false;
}

void WorkerLoop() {
    State& st = S();
    for (;;) {
        int fd = -1;
        {
            std::unique_lock<std::mutex> lk(st.mu);
            st.cv.wait(lk, [&] { return st.stopping || !st.q.empty(); });
            if (st.stopping && st.q.empty()) return;
            fd = st.q.front();
            st.q.pop_front();
        }
        FSyncFn fn = RealFSync();
        if (fn && fn(fd) == 0)
            g_completed.fetch_add(1, std::memory_order_relaxed);
        else
            g_failed.fetch_add(1, std::memory_order_relaxed);
        ::close(fd);
        g_pending.fetch_sub(1, std::memory_order_relaxed);
    }
}

void Enqueue(int dupfd) {
    State& st = S();
    {
        std::lock_guard<std::mutex> lk(st.mu);
        st.q.push_back(dupfd);
    }
    g_queued.fetch_add(1, std::memory_order_relaxed);
    g_pending.fetch_add(1, std::memory_order_relaxed);
    st.cv.notify_one();
}

void EnsureWorker() {
    State& st = S();
    if (st.started) return;
    st.started = true;
    std::thread(WorkerLoop).detach();
}

bool HandleFd(int fd, FSyncFn fallback) {
    if (g_enabled.load(std::memory_order_relaxed) && IsSaveFd(fd)) {
        const int dupfd = ::dup(fd);
        if (dupfd >= 0) {
            EnsureWorker();
            Enqueue(dupfd);
            return true;
        }
    }
    return false;
}

}  // namespace

void InitAsyncSave(const AsyncSaveOptions& opt) {
    if (opt.enable) EnsureWorker();
    g_enabled.store(opt.enable, std::memory_order_release);
    LogLine("[asyncsave] %s", opt.enable ? "on" : "off");
}

AsyncSaveSummary AsyncSaveSnapshot() {
    AsyncSaveSummary s;
    s.queued = g_queued.load();
    s.completed = g_completed.load();
    s.failed = g_failed.load();
    s.enabled = g_enabled.load();
    return s;
}

void AsyncSaveDrain() {
    while (g_pending.load(std::memory_order_relaxed) > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

}  // namespace lp

extern "C" {

int fsync(int fd) {
    if (lp::HandleFd(fd, nullptr)) return 0;
    lp::FSyncFn fn = lp::RealFSync();
    return fn ? fn(fd) : -1;
}

int fdatasync(int fd) {
    if (lp::HandleFd(fd, nullptr)) return 0;
    lp::FSyncFn fn = lp::RealFdatasync();
    return fn ? fn(fd) : -1;
}

}  // extern "C"
