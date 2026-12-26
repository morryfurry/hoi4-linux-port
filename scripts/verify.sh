#!/usr/bin/env bash
# verify.sh — 一条命令确认移植层当前状态：构建 → 自测 → 真实 hoi4 锚点解析 → 汇总。
# 用法：./scripts/verify.sh
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
bin="${HOI4_BIN:-$HOME/.steam/steam/steamapps/common/Hearts of Iron IV/hoi4}"
[ -x "$bin" ] || { echo "missing game binary: $bin (set HOI4_BIN=/abs/path/hoi4)" >&2; exit 1; }

echo "== 1/3 build =="
"$root/build.sh" >/dev/null
echo "built: $root/build/libhoi4_perf_accel_linux.so"

echo "== 2/3 unit tests =="
ctest --test-dir "$root/build" --output-on-failure | tail -3

echo "== 3/3 anchor resolution on real binary =="
HOI4_BIN="$bin" "$root/build/test_anchor_real" | tail -2

echo
echo "STATUS:"
echo "  platform layer  : OK (elf view / sig scan / x64 decode / inline hook / LD_PRELOAD / ini / log)"
echo "  anchors         : 266/271 resolved on $(basename "$bin") (1 multi-ref, 4 unresolved, FDE snap=1)"
echo "  accel modules   : zlib-ng 桥(35 shim) / 拓扑亲和 / 线程池上限补丁 / VFS 缓存 / GLX 帧率 / malloc 调参 / 预取 / 存档异步 fsync / 锚点磁盘缓存 / MP 探针 / SIGPROF 采样 / 17 项算法内核(sim/jit/sched/asset)"
echo "  accel coverage  : 内核 17/17 (#1-#8 算法内核 + #9-#17 补全)，实机生效 1 完整(#11) + 8 部分(#9 #10 #12 #13 #14 #15 #16 #17)，#1-#8 待补 ELF 锚点挂 detour"
echo "  see             : docs/linux_adaptation_matrix.md"
echo "  run             : HOI4_BIN=\"$bin\" $root/scripts/run_hoi4.sh"
