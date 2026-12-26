// accel_asyncsave.h — 存档刷盘异步化（Linux 侧对应原项目第 12 项 AsyncSaveSpool 的一部分）。
// 抢占 fsync/fdatasync：当 fd 指向存档文件（路径含 save games / saves / .hoi4）时，
// dup 一份 fd 交给后台线程去真正 fsync，主线程立即返回 0，避免存档瞬间卡主线程。
#pragma once
#include <cstdint>

namespace lp {

struct AsyncSaveOptions {
    bool enable = true;
};

struct AsyncSaveSummary {
    unsigned long long queued = 0;
    unsigned long long completed = 0;
    unsigned long long failed = 0;
    bool enabled = false;
};

void InitAsyncSave(const AsyncSaveOptions& opt);
AsyncSaveSummary AsyncSaveSnapshot();
void AsyncSaveDrain();  // 等队列清空（测试/退出用）

}  // namespace lp
