#!/usr/bin/env bash
# samp_ingame.sh <label> [ENV=VAL ...] — 跑一轮 playbench，但开着采样/探针/数学计数，
# 结束后把 preload 日志另存给分析，并打印最后一段 [sample-fn]/[sample-rip]/[probe]/[math] 摘要。
set -uo pipefail
label="${1:-samp}"; shift || true
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
envs=(HOI4PA_SAMPLER_HZ=100 HOI4PA_SAMPLER_DUMP_SEC=10 HOI4PA_PROBE=1 HOI4PA_PROBE_DUMP_SEC=10 HOI4PA_MATH_DUMP_SEC=10 "$@")
"$root/scripts/playbench.sh" "$label" "${envs[@]}" | tee /tmp/samp_${label}.out
cp /tmp/hoi4_perf_accel_linux.log /tmp/samp_${label}.preload.log 2>/dev/null || true
echo "=== label=$label preload-log=/tmp/samp_${label}.preload.log ==="
echo "--- last [sample-fn] block ---"
awk '/\[sample-fn\]/{blk=blk"\n"$0; next} blk!=""{b=blk; blk=""} END{if(blk!="")print blk}' /tmp/samp_${label}.preload.log 2>/dev/null | tail -20
echo "--- last [sample-rip-fn] block ---"
awk '/\[sample-rip-fn\]/{blk=blk"\n"$0; next} blk!=""{b=blk; blk=""} END{if(blk!="")print blk}' /tmp/samp_${label}.preload.log 2>/dev/null | tail -40
echo "--- last [math] ---"
grep -a '^\[math\]' /tmp/samp_${label}.preload.log 2>/dev/null | tail -3
echo "--- last [probe] (head 25) ---"
grep -a '^\[probe\]' /tmp/samp_${label}.preload.log 2>/dev/null | tail -156 | head -25
