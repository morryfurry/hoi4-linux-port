// accel_malloc.cpp — mallopt 调参。
#include "accel_malloc.h"

#include <malloc.h>

#include "proc_guard.h"

namespace lp {

bool ApplyAllocTune(const AllocTuneOptions& opt) {
    if (!opt.enable) return false;
    bool any = false;
    if (opt.arena_max > 0) any |= ::mallopt(M_ARENA_MAX, opt.arena_max) != 0;
    if (opt.mmap_threshold > 0) any |= ::mallopt(M_MMAP_THRESHOLD, static_cast<int>(opt.mmap_threshold)) != 0;
    if (opt.trim_threshold > 0) any |= ::mallopt(M_TRIM_THRESHOLD, static_cast<int>(opt.trim_threshold)) != 0;
    if (opt.top_pad > 0) any |= ::mallopt(M_TOP_PAD, static_cast<int>(opt.top_pad)) != 0;
    LogLine("[malloc] arena_max=%d mmap_threshold=%ld trim_threshold=%ld top_pad=%ld applied=%d",
            opt.arena_max, opt.mmap_threshold, opt.trim_threshold, opt.top_pad, any ? 1 : 0);
    return any;
}

}  // namespace lp
