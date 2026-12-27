// accel_spin.h — 任务队列空表自旋环让出补丁（Linux 原生，对应原项目 #9 的 TryPopOrSleep 思路）。
//
// 目标形状（17 字节，hoi4 1.20.2.1 build-id 4b8afdfd...）：
//   f3 90                                  pause
//   49 8b 8c c4 80 01 00 00                mov rcx,[r12+rax*8+0x180]
//   48 85 c9                               test rcx,rcx
//   75 e2                                  jne  <retry xchg>
//   eb ef                                  jmp  <环头>
// 空表路径原本在 pause 里空转；补丁把整段换成 rel32 jmp 到附近跳板，跳板内
// 保留原语义并在判定空表后发一次 sched_yield（syscall 24）再回到环头。
#pragma once
#include <cstddef>
#include <cstdint>

namespace lp {

struct SpinYieldOptions {
    bool enable = true;
    // >0：空表时 nanosleep(sleep_us 微秒) 再回环（真正让出 CPU，给主线程腾核心）；
    // 0：仅 sched_yield（旧行为）。
    int sleep_us = 0;
};

struct SpinYieldResult {
    int patched = 0;          // 成功打补丁的自旋环数
    int failed = 0;           // 命中形状但打补丁失败的数量
    uintptr_t first_site = 0; // 第一个被补丁的环头地址
};

// 扫描 .text 里 17 字节空表自旋环并逐个打让出补丁。
SpinYieldResult InstallSpinYield(const void* text, size_t text_size,
                                 const SpinYieldOptions& o);

// —— 实验补丁：任务线程每 lane 统计计数器的 lock 前缀剥离 ——
// 形状（10 字节）：f0 41 83 84 15 80 01 00 00 01  (lock addl $1,0x180(%r13,%rdx,1))
// 该计数器位于 lane 结构（步长 0x2c0）内，逐 lane 私有；把 f0 改成 90(nop) 去掉原子前缀。
struct LockStripResult {
    int patched = 0;
    int failed = 0;
    uintptr_t first_site = 0;
};
LockStripResult InstallLockStrip(const void* text, size_t text_size);

}  // namespace lp
