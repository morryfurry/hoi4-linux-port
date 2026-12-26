// anchor_cache.h — 锚点解析结果的磁盘缓存（对应原项目 #16 的 PE 头热缓存思路）。
// 以模块 build_id（无则用 text_size+text RVA）为键，缓存 anchor → func_rva，
// 并在命中时校验函数入口前 8 字节指纹，避免镜像变化后误用陈旧结果。
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "anchor_scan.h"
#include "elf_view.h"

namespace lp {

// 默认缓存路径：$HOI4PA_ANCHOR_CACHE > $XDG_CACHE_HOME/hoi4pa/anchor_cache.tsv > ~/.cache/hoi4pa/anchor_cache.tsv
std::string AnchorCacheDefaultPath();
void SetAnchorCachePath(const std::string& path);
std::string AnchorCachePath();

// 带缓存的批量解析：命中且指纹相符直接返回，未命中/失效走 ResolveAnchor 并回写缓存。
std::vector<AnchorResult> ResolveAllAnchorsCached(const ModuleView& m);

// 只读/只写缓存（测试用）。Save 采用 tmp + rename 原子落盘。
bool SaveAnchorCache(const ModuleView& m, const std::vector<AnchorResult>& anchors,
                     const std::string& path);
std::vector<AnchorResult> LoadAnchorCache(const ModuleView& m, const std::string& path,
                                          size_t* total_entries = nullptr);

}  // namespace lp
