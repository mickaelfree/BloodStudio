#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# A game stays open in Blood Studio while another person publishes a map.
# The window must receive it, then publish its own edit. Everything is local.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
out="${1:-}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
[[ -x "$build/BloodStudio" && -x "$build/studio" ]] || { echo "Run make game-tools native first" >&2; exit 2; }
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"

export GIT_CONFIG_GLOBAL="$tmp/gitconfig" HOME="$tmp" XDG_RUNTIME_DIR="$tmp"
git config --global user.name Test
git config --global user.email test@example.invalid
git config --global init.defaultBranch main
git init -q --bare "$tmp/online.git"
"$build/studio" new "$tmp/Seed" >/dev/null
# The coins wait at the start: the game scripts alone decide who wins.
sed -i 's/index \* 10 - 10, 3, -8/index * 2 - 2, 3, 10/' "$tmp/Seed/code/server/Main.blood"
grep -q 'index \* 2 - 2' "$tmp/Seed/code/server/Main.blood"
git -C "$tmp/Seed" init -q
git -C "$tmp/Seed" add -A
git -C "$tmp/Seed" commit -qm start
git -C "$tmp/Seed" push -q "$tmp/online.git" main
git clone -q "$tmp/online.git" "$tmp/agent"
git clone -q "$tmp/online.git" "$tmp/mine"

mkdir "$tmp/shots"
export GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory BLOODSTUDIO_SYNC_MS=300
timeout 45 "$build/test-display" "$build/BloodStudio" --game-test "$tmp/shots" "$tmp/mine/studio.game" >"$tmp/log" 2>&1 &
window=$!
for _ in $(seq 100); do grep -q "game opened" "$tmp/log" && break; sleep 0.1; done
printf 'add Bridge 0 6 -20 6 1 20\npaint 3368601\n' >"$tmp/agent/maps/Bridge.scene"
git -C "$tmp/agent" add -A
git -C "$tmp/agent" commit -qm "Add a bridge"
git -C "$tmp/agent" push -q
if ! wait "$window"; then cat "$tmp/log" >&2; exit 1; fi
grep -q "Game OK" "$tmp/log" || { cat "$tmp/log" >&2; exit 1; }

# The part added in the window is online, in the last map, and nothing else moved.
git -C "$tmp/agent" pull -q --ff-only
test "$(grep -c '^add ' "$tmp/agent/maps/Bridge.scene")" -eq 2
cmp "$tmp/agent/maps/Arena.scene" "$tmp/Seed/maps/Arena.scene"

# Two people change the same map: the online version stays and the local one is kept.
sed -i 's/64 1 40/80 1 80/' "$tmp/agent/maps/Arena.scene"
git -C "$tmp/agent" commit -qam "Wider arena"
git -C "$tmp/agent" push -q
sed -i 's/64 1 40/50 1 50/' "$tmp/mine/maps/Arena.scene"
# Shown first, then agreed to: what was shown, and nothing else.
agreed="$({ "$build/studio" share "$tmp/mine" || true; } | sed -nE 's/.*"revision":"([0-9a-f]{12})".*/\1/p')"
{ "$build/studio" share "$tmp/mine" --yes "$agreed" || true; } | grep -q "pas publié"
grep -q '50 1 50' "$tmp/mine/maps/Arena.scene"
test ! -d "$tmp/mine/.git/rebase-merge"
git -C "$tmp/agent" fetch -q
test "$(git -C "$tmp/agent" rev-list --count HEAD..@{u})" -eq 0
if [[ -n "$out" ]]; then cp "$tmp"/shots/*.png "$out/"; fi
echo "Blood Studio game test passed"
