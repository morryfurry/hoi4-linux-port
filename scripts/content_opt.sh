#!/usr/bin/env bash
# content_opt.sh — 游戏内容层优化（settings.txt + 本地 defines Mod）
# 用法：./scripts/content_opt.sh apply | revert | status
set -euo pipefail
P="$HOME/.local/share/Paradox Interactive/Hearts of Iron IV"
S="$P/settings.txt"
DLC="$P/dlc_load.json"
MODDIR="$P/mod/hoi4pa_content_opt"
MODFILE="$P/mod/hoi4pa_content_opt.mod"
BAK="$P/settings.txt.bak_hoi4pa"
MODREL="mod/hoi4pa_content_opt.mod"

kv() { # $1=key $2=value
  python3 - "$S" "$1" "$2" <<'PY'
import sys, re
path, key, val = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(path, encoding="utf-8").read()
s = re.sub(r'(?m)^(\s*%s=)([^\r\n]*)' % re.escape(key), lambda m: m.group(1) + val, s)
open(path, "w", encoding="utf-8").write(s)
PY
}

case "${1:-status}" in
apply)
  [ -f "$BAK" ] || cp -p "$S" "$BAK"
  kv draw_bloom no
  kv draw_sky no
  kv draw_citysprawl no
  kv draw_hires_terrain no
  kv draw_postfx no
  kv draw_shadows no
  kv draw_weather_effects no
  kv draw_water_reflections no
  kv draw_trees no
  kv disable_3d_model_viewer yes
  kv use_silhouette_portraits yes
  kv use_ingame_browser no
  kv maxanisotropy 0
  kv shadowSize 512
  kv autosave '"YEARLY"'
  kv save_career_to_cloud no
  kv autosave_tocloud no
  python3 - "$DLC" "$MODREL" <<'PY'
import json, sys
p, m = sys.argv[1], sys.argv[2]
d = json.load(open(p))
en = d.setdefault("enabled_mods", [])
if m not in en: en.append(m)
json.dump(d, open(p, "w"))
print("enabled_mods =", en)
PY
  echo "OK: settings patched, mod enabled"
  ;;
revert)
  [ -f "$BAK" ] && cp -p "$BAK" "$S" && echo "settings restored from $BAK"
  python3 - "$DLC" "$MODREL" <<'PY'
import json, sys
p, m = sys.argv[1], sys.argv[2]
d = json.load(open(p))
en = d.get("enabled_mods", [])
if m in en:
    en.remove(m); json.dump(d, open(p, "w")); print("mod disabled")
PY
  ;;
status)
  grep -E "^(force_pow2_textures|language=|autosave=)|draw_bloom|draw_sky|draw_citysprawl|disable_3d_model_viewer|use_silhouette_portraits|use_ingame_browser|maxanisotropy|shadowSize|save_career_to_cloud|autosave_tocloud" "$S" | head -30
  echo ----; cat "$DLC"; echo
  ;;
*) echo "usage: $0 apply|revert|status" >&2; exit 2;;
esac
