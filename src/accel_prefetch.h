// accel_prefetch.h — 启动期文件缓存预热（posix_fadvise WILLNEED）。
// 对应原项目“加载加速”一项的 Linux 原生形态：把游戏根目录里的常用资产推进页缓存。
#pragma once
#include <cstdint>
#include <string>

namespace lp {

struct PrefetchSummary {
    int files = 0;
    uint64_t bytes = 0;
};

// root：游戏目录；max_files：遍历上限（默认 20000）；max_bytes：总字节上限（默认 2 GiB）。
PrefetchSummary PrefetchTree(const std::string& root, int max_files = 20000,
                             uint64_t max_bytes = 2ULL << 30, bool follow_symlinks = false);

}  // namespace lp
