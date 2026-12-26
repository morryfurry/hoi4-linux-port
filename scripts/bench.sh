#!/usr/bin/env bash
# bench.sh — 一次启动的端到端计时：从 exec 到各阶段日志标记。
# 同时记录墙钟秒数与该进程累计 CPU 秒数（utime+stime），CPU 秒数对机器负载更稳。
# 用法：./scripts/bench.sh [label] [preload|raw]
#   preload = 走 run_hoi4.sh（LD_PRELOAD 移植层）；raw = 直接跑 hoi4（基线）
set -uo pipefail
label="${1:-run}"
mode="${2:-preload}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GAME="${HOI4_BIN:-$HOME/.local/share/Steam/steamapps/common/Hearts of Iron IV/hoi4}"
LOGD="$HOME/.local/share/Paradox Interactive/Hearts of Iron IV/logs"
GL="$LOGD/game.log"

pkill -9 -f "Hearts of Iron IV/hoi4$" 2>/dev/null || true
sleep 0.5
: > "$GL" 2>/dev/null || true

ticks=$(getconf CLK_TCK)
t0=$(date +%s.%N)
if [ "$mode" = "raw" ]; then
  (cd "$(dirname "$GAME")" && exec "$GAME" >/tmp/bench_game.out 2>&1) &
else
  (HOI4_BIN="$GAME" exec "$root/scripts/run_hoi4.sh" >/tmp/bench_game.out 2>&1) &
fi
PID=$!
cpu_of() {
  awk '{print ($14+$15)/'"$ticks"'}' "/proc/$1/stat" 2>/dev/null || echo NA
}
t_def=""; t_prov=""; t_reset=""; t_hist=""; t_menu=""
c_def=""; c_prov=""; c_reset=""; c_hist=""; c_menu=""
fallback=420
while :; do
  now=$(date +%s.%N)
  el=$(awk "BEGIN{printf \"%.2f\", $now-$t0}")
  (( $(awk "BEGIN{print ($el>$fallback)}") )) && break
  if [ -z "$t_def" ] && grep -q "4497 defines loaded" "$GL" 2>/dev/null; then
    t_def=$el; c_def=$(cpu_of $PID); fi
  if [ -z "$t_prov" ] && grep -q "Loaded 13414 provinces" "$GL" 2>/dev/null; then
    t_prov=$el; c_prov=$(cpu_of $PID); fi
  if [ -z "$t_reset" ] && grep -q "Resetting game" "$GL" 2>/dev/null; then
    t_reset=$el; c_reset=$(cpu_of $PID); fi
  if [ -z "$t_hist" ] && grep -q "Executing History from 2.1.1.1" "$GL" 2>/dev/null; then
    t_hist=$el; c_hist=$(cpu_of $PID); fi
  if [ -z "$t_menu" ] && grep -q "Executing History from 2.1.1.1 to  1936.1.1.12" "$GL" 2>/dev/null; then
    t_menu=$el; c_menu=$(cpu_of $PID); break; fi
  sleep 0.25
done
pkill -9 -f "Hearts of Iron IV/hoi4$" 2>/dev/null || true
for _ in $(seq 1 50); do pgrep -f "Hearts of Iron IV/hoi4$" >/dev/null || break; sleep 0.2; done
echo "$label,mode=$mode,wall: defines=${t_def:-NA},provinces=${t_prov:-NA},resetting=${t_reset:-NA},history=${t_hist:-NA},menu=${t_menu:-NA}"
echo "$label,mode=$mode,cpu_s: defines=${c_def:-NA},provinces=${c_prov:-NA},resetting=${c_reset:-NA},history=${c_hist:-NA},menu=${c_menu:-NA}"
