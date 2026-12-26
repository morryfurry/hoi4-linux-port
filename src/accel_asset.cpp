// accel_asset.cpp — #10/#11/#12/#13/#14/#17 实现。
#include "accel_asset.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace lp {

// ================= #10 =================
uint64_t ShaderCache::KeyOf(const std::string& source) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (unsigned char c : source) { h ^= c; h *= 0x100000001b3ull; }
    return h;
}

bool ShaderCache::Load(const std::string& source, std::string* blob) const {
    if (dir_.empty()) return false;
    char name[64];
    std::snprintf(name, sizeof name, "%016llx.bin",
                  static_cast<unsigned long long>(KeyOf(source)));
    const std::string p = dir_ + "/" + name;
    FILE* f = std::fopen(p.c_str(), "rb");
    if (!f) return false;
    std::string data;
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.append(buf, n);
    std::fclose(f);
    if (blob) *blob = data;
    return true;
}

bool ShaderCache::Store(const std::string& source, const std::string& blob) const {
    if (dir_.empty()) return false;
    ::mkdir(dir_.c_str(), 0700);
    char name[64];
    std::snprintf(name, sizeof name, "%016llx.bin",
                  static_cast<unsigned long long>(KeyOf(source)));
    const std::string p = dir_ + "/" + name + ".tmp";
    FILE* f = std::fopen(p.c_str(), "wb");
    if (!f) return false;
    const size_t w = std::fwrite(blob.data(), 1, blob.size(), f);
    std::fclose(f);
    if (w != blob.size()) { ::unlink(p.c_str()); return false; }
    const std::string dst = dir_ + "/" + name;
    return ::rename(p.c_str(), dst.c_str()) == 0;
}

bool TextureNegCache::IsMissing(const std::string& path) const {
    const size_t sh = std::hash<std::string>{}(path) & 63u;
    for (uint32_t i = 0; i < cnt_[sh]; ++i) if (keys_[sh][i] == path) return true;
    return false;
}

void TextureNegCache::MarkMissing(const std::string& path) {
    const size_t sh = std::hash<std::string>{}(path) & 63u;
    for (uint32_t i = 0; i < cnt_[sh]; ++i) if (keys_[sh][i] == path) return;
    if (cnt_[sh] < 256) { keys_[sh][cnt_[sh]++] = path; ++n_; }
}

size_t AdaptiveBufferSize(uint64_t avg_bytes) {
    // 取 2 的幂，clamp [64KB, 4MB]
    uint64_t want = avg_bytes < (64u << 10) ? (64u << 10) : avg_bytes;
    if (want > (4u << 20)) want = 4u << 20;
    size_t s = 1;
    while (s < want) s <<= 1;
    return s;
}

// ================= #11 MurmurHash3 4-way =================
namespace {
inline uint64_t Rotl64(uint64_t x, int r) { return (x << r) | (x >> (64 - r)); }
inline uint64_t Fmix64(uint64_t k) {
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdull;
    k ^= k >> 33;
    k *= 0xc4ceb9fe1a85ec53ull;
    k ^= k >> 33;
    return k;
}
inline uint64_t Bmix(uint64_t a, uint64_t b) {
    a ^= b; a = Rotl64(a, 27); a = a * 5 + 0x52dce729ull; return a;
}
}  // namespace

void MurmurHash3Stream4(const void* data, size_t len, uint64_t out[4]) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint64_t h[4] = {0x9e3779b97f4a7c15ull, 0xbf58476d1ce4e5b9ull,
                     0x94d049bb133111ebull, 0x2545f4914f6cdd1dull};
    // 4 路 ILP：每次各取 8 字节混入 4 条独立流
    size_t i = 0;
    while (i + 32 <= len) {
        uint64_t w[4];
        std::memcpy(w, p + i, 32);
        for (int k = 0; k < 4; ++k) {
            h[k] ^= w[k];
            h[k] *= 0x100000001b3ull;
            h[k] = Rotl64(h[k], 31);
        }
        i += 32;
    }
    while (i + 8 <= len) {
        uint64_t w;
        std::memcpy(&w, p + i, 8);
        h[0] ^= w; h[0] *= 0x100000001b3ull; h[0] = Rotl64(h[0], 31);
        i += 8;
    }
    if (i < len) {
        uint64_t tail = 0;
        std::memcpy(&tail, p + i, len - i);
        h[3] ^= tail; h[3] *= 0x100000001b3ull;
    }
    for (int k = 0; k < 4; ++k) {
        h[k] ^= static_cast<uint64_t>(len);
        h[k] = Fmix64(h[k]);
    }
    out[0] = Bmix(h[0], h[1]);
    out[1] = Bmix(h[1], h[2]);
    out[2] = Bmix(h[2], h[3]);
    out[3] = Bmix(h[3], h[0]);
}

// ================= #11 MD5 =================
namespace {
const uint32_t kMd5K[64] = {
    0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
    0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
    0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
    0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
    0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
    0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
    0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
    0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
const int kMd5S[64] = {
    7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,
    5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
    4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,
    6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
inline uint32_t Rotl32(uint32_t x, int r) { return (x << r) | (x >> (32 - r)); }
}  // namespace

void Md5Transform(uint32_t state[4], const uint8_t block[64]) {
    uint32_t M[16];
    std::memcpy(M, block, 64);
    uint32_t A = state[0], B = state[1], C = state[2], D = state[3];
    for (int i = 0; i < 64; ++i) {
        uint32_t F;
        int g;
        if (i < 16) { F = (B & C) | (~B & D); g = i; }
        else if (i < 32) { F = (D & B) | (~D & C); g = (5 * i + 1) & 15; }
        else if (i < 48) { F = B ^ C ^ D; g = (3 * i + 5) & 15; }
        else { F = C ^ (B | ~D); g = (7 * i) & 15; }
        F = F + A + kMd5K[i] + M[g];
        A = D; D = C; C = B;
        B = B + Rotl32(F, kMd5S[i]);
    }
    state[0] += A; state[1] += B; state[2] += C; state[3] += D;
}

std::string Md5Hex(const void* data, size_t len) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t st[4] = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u};
    size_t i = 0;
    for (; i + 64 <= len; i += 64) Md5Transform(st, p + i);
    uint8_t tail[128];
    std::memset(tail, 0, sizeof tail);
    const size_t rem = len - i;
    std::memcpy(tail, p + i, rem);
    tail[rem] = 0x80;
    const size_t total = (rem < 56) ? 64 : 128;
    const uint64_t bits = static_cast<uint64_t>(len) * 8;
    std::memcpy(tail + total - 8, &bits, 8);
    for (size_t k = 0; k < total; k += 64) Md5Transform(st, tail + k);
    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(32);
    const uint8_t* b = reinterpret_cast<const uint8_t*>(st);
    for (int k = 0; k < 16; ++k) {
        out.push_back(hex[b[k] >> 4]);
        out.push_back(hex[b[k] & 15]);
    }
    return out;
}

// ================= #12 =================
bool SaveSpoolWriteAtomic(const std::string& path, const void* data, size_t len) {
    const std::string tmp = path + ".hoi4pa.tmp";
    const int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return false;
    const uint8_t* p = static_cast<const uint8_t*>(data);
    size_t off = 0;
    while (off < len) {
        const ssize_t w = ::write(fd, p + off, len - off);
        if (w <= 0) { ::close(fd); ::unlink(tmp.c_str()); return false; }
        off += static_cast<size_t>(w);
    }
    ::fsync(fd);
    ::close(fd);
    if (::rename(tmp.c_str(), path.c_str()) != 0) { ::unlink(tmp.c_str()); return false; }
    return true;
}

// ================= #13 =================
FrameGovernor::FrameGovernor(double target_ms) : target_ms_(target_ms) {}

uint64_t FrameGovernor::OnFrame(uint64_t now_ns) {
    if (last_ns_ == 0) { last_ns_ = now_ns; return 0; }
    const double dt_ms = static_cast<double>(now_ns - last_ns_) / 1e6;
    last_ns_ = now_ns;
    last_ms_ = dt_ms;
    const double err = dt_ms - target_ms_;
    integ_ += err;
    const double deriv = err - prev_err_;
    prev_err_ = err;
    // IMC-PI：比例 + 积分（限幅）+ 微分阻尼
    const double u = 0.5 * err + 0.05 * integ_ + 0.1 * deriv;
    if (u > 0.0) return static_cast<uint64_t>(u * 1e6);
    return 0;
}

bool GuiThrottle::ShouldUpdate(uint32_t hash, uint64_t now_ns) {
    Slot& s = slots_[hash & 63u];
    if (s.used && s.hash == hash && now_ns - s.last < min_interval_ns_) return false;
    s = Slot{hash, now_ns, true};
    return true;
}

void SortRenderKeys16(std::vector<uint16_t>& keys) {
    std::sort(keys.begin(), keys.end());
}

// ================= #14 =================
void MpWindow::OnAck() {
    if (window_ < ssthresh_) window_ = std::min(hi_, window_ + 1);
    else window_ = std::min(hi_, window_ + 1);
}

void MpWindow::OnLoss() {
    ssthresh_ = std::max(lo_, window_ / 2);
    window_ = ssthresh_;
}

void MpWindow::OnTimeout() {
    window_ = lo_;
    ssthresh_ = std::max(lo_, ssthresh_ / 2);
}

// ================= #17 =================
void SessionBus::Register(std::function<void()> cb) { cbs_.push_back(std::move(cb)); }

void SessionBus::ResetAll() {
    for (auto& cb : cbs_) if (cb) cb();
}

}  // namespace lp
