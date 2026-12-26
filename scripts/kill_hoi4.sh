#!/usr/bin/env bash
# killall.sh — 清理 hoi4 残留与僵尸
pkill -9 -f "Hearts of Iron IV/hoi4$" 2>/dev/null || true
for _ in $(seq 1 50); do pgrep -f "Hearts of Iron IV/hoi4$" >/dev/null || break; sleep 0.2; done
echo "remaining: $(pgrep -af "Hearts of Iron IV/hoi4" | wc -l)"
