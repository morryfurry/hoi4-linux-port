// accel_topo.h — CPU 拓扑识别与线程亲和（Linux 侧对应原项目第 9 项：大小核线程池驯服）。
// 读 /sys/devices/system/cpu/cpu*/ 下的 topology/* 与 cpu_capacity，
// 每个物理核选一个最高算力逻辑核，写入全局掩码；按配置对当前线程与新线程生效。
#pragma once

namespace lp {

struct TopologySummary {
    int cpus = 0;            // 在线逻辑核数
    int physical_cores = 0;  // 物理核数（按 core_id + pkg 去重）
    bool smt = false;
    bool hybrid = false;     // 存在不同 cpu_capacity（P/E 核或大小核）
    int selected = 0;        // 写入掩码的逻辑核数
};

// enable_pin: 给当前线程设亲和掩码；hook_pthread: 拦截 pthread_create 给新线程也设。
TopologySummary InitTopology(bool enable_pin, bool hook_pthread);
// 给调用线程套用已算出的掩码（未启用时无动作）。
void ApplyTopologyToCurrentThread();

}  // namespace lp
