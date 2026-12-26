// accel_prefetch.cpp — 用 posix_fadvise(WILLNEED) 把游戏目录文件推入页缓存。
#include "accel_prefetch.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstring>
#include <string>

#include "proc_guard.h"

namespace lp {
namespace {

bool HasExt(const std::string& name, const char* const* exts, int n) {
    const char* dot = std::strrchr(name.c_str(), '.');
    if (!dot) return false;
    for (int i = 0; i < n; ++i) {
        if (std::strcmp(dot, exts[i]) == 0) return true;
    }
    return false;
}

const char* const kExts[] = {".dds", ".tga", ".png", ".jpg", ".csv", ".txt", ".yml", ".lua",
                             ".gui", ".gfx", ".dds", ".bmp", ".ogg", ".wav", ".asset",
                             ".dylib", ".so", ".bin", ".dds"};
constexpr int kExtCount = static_cast<int>(sizeof(kExts) / sizeof(kExts[0]));

}  // namespace

PrefetchSummary PrefetchTree(const std::string& root, int max_files, uint64_t max_bytes,
                             bool follow_symlinks) {
    PrefetchSummary sum;
    if (root.empty() || max_files <= 0) return sum;

    struct DirStack {
        std::string path;
    };
    std::string stack[64];
    int sp = 0;
    stack[sp++] = root;

    while (sp > 0 && sum.files < max_files && sum.bytes < max_bytes) {
        const std::string dir = stack[--sp];
        DIR* d = opendir(dir.c_str());
        if (!d) continue;
        struct dirent* de;
        while ((de = readdir(d)) != nullptr) {
            if (std::strcmp(de->d_name, ".") == 0 || std::strcmp(de->d_name, "..") == 0) continue;
            std::string full = dir;
            if (full.back() != '/') full += '/';
            full += de->d_name;

            struct stat st;
            const bool is_dir =
                (de->d_type == DT_DIR) ||
                (de->d_type == DT_UNKNOWN && ::stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode));
            if (is_dir) {
                if (sp < 64) stack[sp++] = full;
                continue;
            }
            if (de->d_type == DT_LNK && !follow_symlinks) continue;
            if (de->d_type == DT_REG || de->d_type == DT_UNKNOWN) {
                const bool want = de->d_type == DT_UNKNOWN || HasExt(de->d_name, kExts, kExtCount);
                if (!want) continue;
                const int fd = ::open(full.c_str(), O_RDONLY | O_CLOEXEC);
                if (fd < 0) continue;
                if (::fstat(fd, &st) == 0 && S_ISREG(st.st_mode)) {
                    if (sum.bytes + static_cast<uint64_t>(st.st_size) <= max_bytes) {
                        (void)::posix_fadvise(fd, 0, 0, POSIX_FADV_WILLNEED);
                        sum.files++;
                        sum.bytes += static_cast<uint64_t>(st.st_size);
                    }
                }
                ::close(fd);
            }
        }
        closedir(d);
    }
    LogLine("[prefetch] files=%d bytes=%llu root=%s", sum.files,
            static_cast<unsigned long long>(sum.bytes), root.c_str());
    return sum;
}

}  // namespace lp
