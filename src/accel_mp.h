// accel_mp.h — #14 联机传档探针：只统计 MP 分片收发相关锚点的调用速率，
// 用来判断是否值得继续移植 hoI4_mp_accel 的 in-flight chunk 窗口控制。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "anchor_scan.h"

namespace lp {

// 5 个 MP 锚点名（都来自 AnchorNames()）。
std::vector<std::string> MpAnchorNames();

// 在 anchors 里挑中的锚点上注册透传探针（调用方随后 ApplyHookSpecs + ProbeBindInstalled）。
void EnableMpProbe(const std::vector<AnchorResult>& anchors);

// 打印自上次调用以来的每秒速率 + 累计计数。
void MpDumpRates();

// 后台每 interval_sec 秒打印一次速率（<=0 不开）。
void MpStartDumpThread(int interval_sec);

}  // namespace lp
