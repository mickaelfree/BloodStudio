#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The screens of a game while it plays: where every element is, then the same
# invented game in a window at two sizes, with clicks, wheel and pictures, and
# at last in Blood Studio itself. Nothing is online. With an argument, the pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
here="$root/tests/sim/gui"
[[ -x "$build/bloodstudio-luau" && -x "$build/studio" && -x "$build/BloodStudio" ]] || { echo "Run make game-tools native first" >&2; exit 2; }
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.26}"
lune="$build/tools/lune"
[[ -x "$lune" ]] || bash "$root/tools/install-rojo-lune.sh" "$build/tools" >/dev/null
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# Alone on the machine: this part measures time.
bash "$here/run.sh"
bash "$here/window/build.sh"
play() { # FOLDER WIDTH HEIGHT
  mkdir -p "$1"
  HOME="$tmp" XDG_RUNTIME_DIR="$tmp" GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory \
    timeout 60 "$build/test-display" "$build/guiwindow" "$1" "$build/bloodstudio-luau" \
    "$here/window/Screens.client.luau" "$here/window/story.txt" "$2" "$3"
}
play "$tmp/a" 1280 720
play "$tmp/a" 800 600
play "$tmp/b" 1280 720
test "$(ls "$tmp/a" | wc -l)" -eq 14
for picture in "$tmp"/b/*.png; do cmp "$picture" "$tmp/a/$(basename "$picture")"; done

# Play in Blood Studio: the first button opens the shop, the wheel moves the list.
cat >"$tmp/seed.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local game = roblox.Instance.new("DataModel")
local start = roblox.Instance.new("SpawnLocation")
start.Name, start.Anchored, start.Size, start.CFrame = "Start", true, roblox.Vector3.new(60, 1, 60), roblox.CFrame.new(0, 0, 0)
start.Color = roblox.Color3.fromRGB(80, 140, 90)
start.Parent = game:GetService("Workspace")
fs.writeFile(process.args[1], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/seed.luau" "$tmp/Screens.rbxl"
"$build/studio" import "$tmp/Screens.rbxl" "$tmp/Screens" >/dev/null
mkdir -p "$tmp/Screens/src/StarterPlayer/StarterPlayerScripts" "$tmp/home"
cp "$here/window/Screens.client.luau" "$tmp/Screens/src/StarterPlayer/StarterPlayerScripts/"
HOME="$tmp/home" XDG_RUNTIME_DIR="$tmp/home" TMPDIR="$tmp/home" GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark \
  GSETTINGS_BACKEND=memory BLOODSTUDIO_TEST_PLAY=screens timeout 60 \
  "$build/test-display" "$build/BloodStudio" --game-test "$tmp/a" "$tmp/Screens/studio.game" >"$tmp/log" 2>&1 || { cat "$tmp/log" >&2; exit 1; }
grep -q "Play OK" "$tmp/log" || { cat "$tmp/log" >&2; exit 1; }
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; cp "$tmp"/a/*.png "$1/"; fi
echo "play screens test passed"
