#!/usr/bin/env bash
# 启动器：LD_PRELOAD 方式挂载原生 Linux 移植层。
# 用法：HOI4_BIN=/abs/path/to/hoi4 ./scripts/run_hoi4.sh
set -euo pipefail
: "${HOI4_BIN:?set HOI4_BIN=/abs/path/to/hoi4 (原生 Linux 可执行文件)}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
so="$root/build/libhoi4_perf_accel_linux.so"
[ -f "$so" ] || { echo "missing $so, run ./build.sh first" >&2; exit 1; }
export HOI4PA_INI="${HOI4PA_INI:-$root/config/hoi4_perf_accel.ini}"
# 可选：用 tcmalloc 替换 glibc malloc（HOI4PA_TCMALLOC=1，实测 CPU 秒约 -4%）
if [ "${HOI4PA_TCMALLOC:-0}" = "1" ]; then
  for cand in /usr/lib/libtcmalloc_minimal.so.4 /usr/lib/libtcmalloc.so.4 /usr/lib64/libtcmalloc_minimal.so.4; do
    if [ -f "$cand" ]; then
      export LD_PRELOAD="$cand${LD_PRELOAD:+:$LD_PRELOAD}"
      echo "[run_hoi4] tcmalloc: $cand" >&2
      break
    fi
  done
fi
export LD_PRELOAD="$so${LD_PRELOAD:+:$LD_PRELOAD}"
exec "$HOI4_BIN" "$@"
