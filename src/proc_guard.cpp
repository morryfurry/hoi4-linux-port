// proc_guard.cpp
#include "proc_guard.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>

namespace lp {

namespace {

std::mutex g_log_mu;
std::string g_log_path;

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string Lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

std::string SelfExeName() {
    char buf[4096]{};
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return {};
    std::string p(buf, static_cast<size_t>(n));
    size_t pos = p.find_last_of('/');
    return pos == std::string::npos ? p : p.substr(pos + 1);
}

bool IsHostProcess(const std::string& expect) {
    const char* skip = std::getenv("HOI4PA_SKIP_HOST_CHECK");
    if (skip && skip[0] == '1') return true;
    const std::string self = SelfExeName();
    if (self == expect) return true;
    // 允许带扩展名/调试后缀的变体：hoi4.exe / hoi4_native
    return self.rfind(expect, 0) == 0 && self.size() > expect.size() &&
           (self[expect.size()] == '.' || self[expect.size()] == '_');
}

uint64_t NowNs() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1000000000ull +
           static_cast<uint64_t>(ts.tv_nsec);
}

int CurrentTid() {
    return static_cast<int>(syscall(SYS_gettid));
}

bool IniFile::Load(const std::string& path) {
    kv.clear();
    std::ifstream f(path);
    if (!f) return false;
    std::string line, section;
    bool first = true;
    while (std::getline(f, line)) {
        if (first && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);  // UTF-8 BOM
        }
        first = false;
        std::string t = Trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#') continue;
        if (t[0] == '[' && t.back() == ']') {
            section = Lower(Trim(t.substr(1, t.size() - 2)));
            continue;
        }
        const size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        std::string k = Lower(Trim(t.substr(0, eq)));
        std::string v = Trim(t.substr(eq + 1));
        kv[section + "." + k] = v;
    }
    return true;
}

std::string IniFile::Get(const std::string& section, const std::string& key,
                         const std::string& def) const {
    auto it = kv.find(Lower(section) + "." + Lower(key));
    return it == kv.end() ? def : it->second;
}

int IniFile::GetInt(const std::string& section, const std::string& key, int def) const {
    const std::string v = Get(section, key, {});
    if (v.empty()) return def;
    char* end = nullptr;
    long n = std::strtol(v.c_str(), &end, 0);
    if (end == v.c_str()) return def;
    return static_cast<int>(n);
}

void LogInit(const std::string& path) {
    std::lock_guard<std::mutex> g(g_log_mu);
    g_log_path = path;
}

void LogLine(const char* fmt, ...) {
    char buf[2048]{};
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    std::lock_guard<std::mutex> g(g_log_mu);
    const std::string line = std::string(buf) + "\n";
    if (g_log_path.empty()) {
        std::fputs(line.c_str(), stderr);
        return;
    }
    const int fd = ::open(g_log_path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;
    (void)::write(fd, line.data(), line.size());
    ::close(fd);
}

std::string SelfLibDir() {
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(&SelfLibDir), &info) == 0 || !info.dli_fname) return {};
    std::string p(info.dli_fname);
    size_t pos = p.find_last_of('/');
    return pos == std::string::npos ? std::string(".") : p.substr(0, pos);
}

}  // namespace lp
