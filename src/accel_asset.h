// accel_asset.h — #10 资产缓存 / #11 高速哈希 / #12 存档 spool / #13 帧率治理
//                 / #14 联机窗口 / #17 会话生命周期。
#pragma once
#include <cstdint>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace lp {

// ---- #10 着色器/纹理缓存 ----
class ShaderCache {
public:
    explicit ShaderCache(std::string dir) : dir_(std::move(dir)) {}
    bool Load(const std::string& source, std::string* blob) const;
    bool Store(const std::string& source, const std::string& blob) const;
    static uint64_t KeyOf(const std::string& source);
    const std::string& Dir() const { return dir_; }

private:
    std::string dir_;
};

// 64 分片缺失纹理负缓存
class TextureNegCache {
public:
    bool IsMissing(const std::string& path) const;
    void MarkMissing(const std::string& path);
    size_t Size() const { return n_; }

private:
    mutable std::string keys_[64][256];
    mutable uint32_t cnt_[64] = {};
    size_t n_ = 0;
};

// 自适应读缓冲：按历史平均读大小选 buffer
size_t AdaptiveBufferSize(uint64_t avg_bytes);

// ---- #11 MurmurHash3 4 路 ILP + MD5 ----
void MurmurHash3Stream4(const void* data, size_t len, uint64_t out[4]);
void Md5Transform(uint32_t state[4], const uint8_t block[64]);
std::string Md5Hex(const void* data, size_t len);

// ---- #12 存档 spool：原子写 ----
bool SaveSpoolWriteAtomic(const std::string& path, const void* data, size_t len);

// ---- #13 帧率治理 ----
class FrameGovernor {
public:
    explicit FrameGovernor(double target_ms = 16.0);
    // 返回本帧应 sleep 的纳秒数（0 表示不睡）
    uint64_t OnFrame(uint64_t now_ns);
    double LastIntervalMs() const { return last_ms_; }
    double Integral() const { return integ_; }

private:
    double target_ms_;
    double last_ms_ = 0.0;
    double integ_ = 0.0;
    double prev_err_ = 0.0;
    uint64_t last_ns_ = 0;
};

// 脚本 GUI 节流：同一 hash 在 min_interval 内只放行一次
class GuiThrottle {
public:
    explicit GuiThrottle(uint64_t min_interval_ns = 100000000ull)
        : min_interval_ns_(min_interval_ns) {}
    bool ShouldUpdate(uint32_t hash, uint64_t now_ns);

private:
    uint64_t min_interval_ns_;
    struct Slot { uint32_t hash = 0; uint64_t last = 0; bool used = false; };
    Slot slots_[64];
};

void SortRenderKeys16(std::vector<uint16_t>& keys);

// ---- #14 联机传档窗口（AIMD）----
class MpWindow {
public:
    explicit MpWindow(uint32_t initial = 8, uint32_t lo = 8, uint32_t hi = 48)
        : window_(initial), lo_(lo), hi_(hi) {}
    void OnAck();
    void OnLoss();
    void OnTimeout();
    uint32_t Window() const { return window_; }
    uint32_t Ssthresh() const { return ssthresh_; }

private:
    uint32_t window_, lo_, hi_;
    uint32_t ssthresh_ = 32;
};

// ---- #17 会话生命周期总线 ----
class SessionBus {
public:
    void Register(std::function<void()> cb);
    void ResetAll();
    size_t Size() const { return cbs_.size(); }

private:
    std::vector<std::function<void()>> cbs_;
};

}  // namespace lp
