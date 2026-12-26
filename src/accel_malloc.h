// accel_malloc.h — glibc 分配器调参（对应原项目 mimalloc 槽位：Linux 侧用 mallopt 近似）。
#pragma once

namespace lp {

struct AllocTuneOptions {
    int arena_max = 4;             // 限制 arena 数，减少跨 arena 锁竞争/碎片
    long mmap_threshold = 1 << 20; // 1 MiB 以上走 mmap 阈值
    long trim_threshold = 32 << 20;
    long top_pad = 1 << 20;
    bool enable = true;
};

// 返回 true 表示至少一项 mallopt 生效。
bool ApplyAllocTune(const AllocTuneOptions& opt);

}  // namespace lp
