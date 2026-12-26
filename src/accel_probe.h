// accel_probe.h — 运行时探针：给锚点函数装透传计数桩（不改行为），
// 定期把每个函数的调用次数写进日志，用于决定下一轮先移植哪几个 (#1-#8) 的热函数。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "anchor_scan.h"
#include "hook_x64.h"

namespace lp {

// 按 CSV（或 "all"）挑锚点；返回去重后的名字列表。
std::vector<std::string> ProbeSelectAnchors(const std::string& csv);

// 直接对任意函数装一个探针（测试/手动用）；成功时 out 里是已装好的 Hook。
bool ProbeInstallFunction(const std::string& name, void* target, Hook& out,
                          const char** err = nullptr);

// 对 ResolveAllAnchorsCached 的结果里挑中的锚点建 HookSpec（调用方随后 ApplyHookSpecs）。
void ProbeRegisterAnchors(const std::vector<AnchorResult>& anchors,
                          const std::vector<std::string>& names);

// ApplyHookSpecs 完成后调用：给探针桩回填 trampoline。
void ProbeBindInstalled(const std::vector<Hook>& installed);

// 当前计数（测试断言用）。
uint64_t ProbeCount(const std::string& name);

// 把全部计数写进日志。
void ProbeDump();

// 启动后台线程每 interval_sec 秒 dump 一次（interval_sec<=0 不开）。
void ProbeStartDumpThread(int interval_sec);

}  // namespace lp
