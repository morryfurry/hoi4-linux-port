// accel_threadpool.h — #9 线程池上限（Linux 侧可落地部分）。
// 1) 在 "Cannot create more than max number of task threads" 的锚点函数上装计数探针，
//    统计触发上限的次数（真正撞上限才会走到日志分支）。
// 2) 可选的原地补丁：把上限比较常量 0x40（64 个任务线程）改成 cap（1..127），
//    见 disasm 0x36716cd: cmp $0x40,%eax; jl -> 继续创建。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "anchor_scan.h"
#include "elf_view.h"

namespace lp {

struct ThreadPoolOptions {
    bool patch_cap = true;      // 是否改上限常量
    int  cap = 127;             // 1..127（cmp eax, imm8 的 imm8 是有符号，上限 127）
    bool install_probe = true;  // 是否装上限触发计数探针
};

struct ThreadPoolResult {
    bool        patched = false;
    bool        probe_registered = false;
    int         old_cap = 0;
    int         new_cap = 0;
    std::string note;
};

// 上限比较点 RVA（cmp $0x40,%eax 的 imm8 字节）。
constexpr uint64_t kThreadLimitCapRva = 0x36716cf;

ThreadPoolResult EnableThreadPool(const ModuleView& mv,
                                  const std::vector<AnchorResult>& anchors,
                                  const ThreadPoolOptions& o);

// 当前探针计数（触发“创建超过上限”日志的次数）。
uint64_t ThreadPoolLimitHits();

// 原地写一个可执行字节（mprotect 临时 RWX，写完恢复 RX）。
// 写入前校验 expect，不匹配则不动并返回 false。
bool PatchExecByte(void* addr, uint8_t expect, uint8_t value, const char** err = nullptr);

}  // namespace lp
