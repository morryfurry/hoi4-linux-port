// accel_yield.h — 引擎工作线程 idle 自旋里的 sched_yield@plt 调用（hoi4 有 9 处，
// 0x366e22a..0x366f376 六个 + 0x2107734 等）在 2 核机器上是纯系统调用开销：
// 采样的 200 秒对局窗口里 __sched_yield 占 9.1% 样本。抢占期间把大部分 yield
// 换成短 pause 自旋（每 N 次仍真让出，防饿死），可省下内核态时间。
#pragma once
#include <cstdint>

namespace lp {

struct YieldAccelOptions {
    bool enable = true;
    int spin_pauses = 64;   // 每次 yield 的 pause 次数
    int yield_every = 16;   // 每 N 次 yield 调一次真 sched_yield
    int sleep_us = 0;       // >0：yield 改为 nanosleep(该微秒数)，把 CPU 让给主线程
};

void InitYieldAccel(const YieldAccelOptions& o);

struct YieldAccelStats {
    uint64_t calls = 0;
    uint64_t spun = 0;
    uint64_t yielded = 0;
    uint64_t slept = 0;
};
YieldAccelStats YieldAccelSnapshot();
void YieldAccelDump();

}  // namespace lp
