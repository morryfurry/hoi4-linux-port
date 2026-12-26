// accel_mp.cpp
#include "accel_mp.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "accel_probe.h"
#include "proc_guard.h"

namespace lp {
namespace {

struct MpAnchorDef {
    const char* anchor;
    const char* tag;
};

constexpr MpAnchorDef kMpAnchors[] = {
    {"CSendChunk Execute: chunk ", "csend_chunk"},
    {"Sending chunk ", "send_chunk"},
    {"Sending blob size ", "send_blob"},
    {"Chunk Received [", "recv_chunk"},
    {"Packet of ", "packet"},
};
constexpr int kMpCount = static_cast<int>(sizeof(kMpAnchors) / sizeof(kMpAnchors[0]));

struct MpState {
    uint64_t last_total[kMpCount] = {};
    uint64_t last_ns = 0;
};

MpState& State() {
    static auto* s = new MpState();
    return *s;
}

}  // namespace

std::vector<std::string> MpAnchorNames() {
    std::vector<std::string> out;
    out.reserve(kMpCount);
    for (int i = 0; i < kMpCount; ++i) out.emplace_back(kMpAnchors[i].anchor);
    return out;
}

void EnableMpProbe(const std::vector<AnchorResult>& anchors) {
    ProbeRegisterAnchors(anchors, MpAnchorNames());
    LogLine("[mp] probe registered anchors=%d", kMpCount);
}

void MpDumpRates() {
    MpState& s = State();
    const uint64_t now = NowNs();
    const double dt = s.last_ns ? static_cast<double>(now - s.last_ns) / 1e9 : 0.0;
    s.last_ns = now;

    for (int i = 0; i < kMpCount; ++i) {
        const uint64_t total = ProbeCount(kMpAnchors[i].anchor);
        const uint64_t delta = total - s.last_total[i];
        s.last_total[i] = total;
        const double rate = dt > 0.0 ? static_cast<double>(delta) / dt : 0.0;
        LogLine("[mp] %-12s total=%-10llu delta=%-8llu rate=%.1f/s",
                kMpAnchors[i].tag, static_cast<unsigned long long>(total),
                static_cast<unsigned long long>(delta), rate);
    }
}

void MpStartDumpThread(int interval_sec) {
    if (interval_sec <= 0) return;
    std::thread([interval_sec] {
        for (;;) {
            std::this_thread::sleep_for(std::chrono::seconds(interval_sec));
            MpDumpRates();
        }
    }).detach();
    LogLine("[mp] rate dump thread every %ds", interval_sec);
}

}  // namespace lp
