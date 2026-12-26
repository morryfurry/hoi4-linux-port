// proc_guard.h — 进程级环境读取 + ini 解析 + 日志（Linux 版 os/common 替代）。
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

namespace lp {

// /proc/self/exe 的 basename（如 "hoi4"）。
std::string SelfExeName();
// 宿主判定：basename 命中白名单（默认 {"hoi4"}），环境变量 HOI4PA_SKIP_HOST_CHECK=1 时跳过。
bool IsHostProcess(const std::string& expect = "hoi4");
// 单调时钟纳秒。
uint64_t NowNs();
// 当前线程 id（gettid）。
int CurrentTid();

struct IniFile {
    std::unordered_map<std::string, std::string> kv;  // "section.key" → value
    bool Load(const std::string& path);
    std::string Get(const std::string& section, const std::string& key,
                    const std::string& def = {}) const;
    int GetInt(const std::string& section, const std::string& key, int def) const;
};

// 极简线程安全日志（append 到文件；空路径则 stderr）。
void LogInit(const std::string& path);
void LogLine(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

// 取 .so 自身所在目录（dladdr）。
std::string SelfLibDir();

}  // namespace lp
