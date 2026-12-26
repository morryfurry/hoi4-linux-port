// accel_vfs.h — 64 分片 VFS 元数据缓存（Linux 侧对应原项目第 10 项：VFS 探测热路径）。
// 通过 LD_PRELOAD 抢占 hoi4 导入的 access/stat/lstat，按路径缓存结果与 errno，
// 短 TTL 自动过期；存档目录与 /proc /sys /dev 直通不缓存。
#pragma once

namespace lp {

struct VfsCacheSummary {
    unsigned long long hits = 0;
    unsigned long long misses = 0;
    int ttl_ms = 0;
    bool enabled = false;
};

void InitVfsCache(bool enable, int ttl_ms);
VfsCacheSummary VfsCacheSnapshot();
void VfsCacheClear();

}  // namespace lp
