#!/usr/bin/env bash
# playbench.sh <label> [ENV=VAL ...] — 自动进德国 1936、5 速，量 40s 平均 FPS 与 CPU 秒。
# 坐标按实机截图核对（1920x1080）：
#   单人游戏(960,292) → 开始游戏(960,419) → 剧本 1936 瓦片(828,444) → 选择剧本(1111,755)
#   → 选择国家(1049,878) → 开始(1785,1038)
# 主菜单在 “Executing History from 2.1.1.1” 后约 20–35s 才出现（probe：17s 还是预热画面，21s 已是主菜单）。
set -uo pipefail
label="$1"; shift
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GAME="$HOME/.local/share/Steam/steamapps/common/Hearts of Iron IV/hoi4"
GL="$HOME/.local/share/Paradox Interactive/Hearts of Iron IV/logs/game.log"
PLOG=/tmp/hoi4_perf_accel_linux.log
out=/tmp/playbench_$label.log

"$root/scripts/kill_hoi4.sh" >/dev/null 2>&1
: > "$PLOG"; : > "$GL"
setsid env HOI4_BIN="$GAME" HOI4PA_FPS_LOG=1 "$@" "$root/scripts/run_hoi4.sh" >/tmp/pb_$label.out 2>&1 < /dev/null &
for i in $(seq 1 260); do
  grep -aq "Executing History from 2.1.1.1" "$GL" 2>/dev/null && break
  sleep 1
done
sleep 75
xid=$(/tmp/xfind 2>/dev/null | awk '/Hearts of Iron IV/{print $1; exit}')
echo "$label xid=$xid t=$(date +%T)"
[ -n "${xid:-}" ] || { echo "$label FAILED no-window"; exit 1; }
/tmp/xs2 "$xid" 960 292  >/dev/null 2>&1; sleep 5
/tmp/xs2 "$xid" 960 419  >/dev/null 2>&1; sleep 12
/tmp/xs2 "$xid" 828 444  >/dev/null 2>&1; sleep 2
/tmp/xs2 "$xid" 1111 755 >/dev/null 2>&1; sleep 18
/tmp/xs2 "$xid" 1049 878 >/dev/null 2>&1; sleep 18
/tmp/xs2 "$xid" 1785 1038 >/dev/null 2>&1
for i in $(seq 1 120); do
  grep -aq "End RestoreDeviceObjects" "$GL" 2>/dev/null && break
  sleep 1
done
sleep 22
pid=$(pgrep -f "Hearts of Iron IV/hoi4$" | head -1)
# 暂停中的地图也是 60fps，只有 5 速推进才会掉到 4–14fps；space 在加载期会被吃掉 → 重试到真跑起来为止
for attempt in 1 2 3; do
  /tmp/xk "$xid" space >/dev/null 2>&1; sleep 1.5
  for i in 1 2 3 4; do /tmp/xk "$xid" KP_Add >/dev/null 2>&1; sleep 0.6; done
  sleep 8
  last=$(grep -a "^\[fps\]" "$PLOG" | tail -1 | sed 's/.*avg=//')
  echo "$label attempt=$attempt avg=$last"
  awk -v a="$last" 'BEGIN{exit !(a<45)}' && break
  /tmp/xk "$xid" space >/dev/null 2>&1; sleep 1
done
sleep 2
touch /tmp/hoi4pa_sampler_reset 2>/dev/null || true
c1=$(awk '{print ($14+$15)}' /proc/$pid/stat 2>/dev/null || echo 0)
sleep 40
c2=$(awk '{print ($14+$15)}' /proc/$pid/stat 2>/dev/null || echo 0)
grep -a "^\[fps\]" "$PLOG" | tail -14 | tee "$out"
awk -v a="$c1" -v b="$c2" -v hz="$(getconf CLK_TCK)" 'BEGIN{printf "cpu_40s=%.2f\n", (b-a)/hz}' | tee -a "$out"
top -H -b -n 1 -p "$pid" 2>/dev/null | head -22 | tee -a "$out"
spectacle -b -n -f -o /tmp/pb_${label}.png >/dev/null 2>&1
"$root/scripts/kill_hoi4.sh" >/dev/null 2>&1
echo "$label done $(date +%T)"
