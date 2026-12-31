#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The screens of a game while it plays: where every element is, then the same
# invented game in a window at two sizes, with clicks, wheel and pictures.
# Nothing is online. With an argument, the pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
here="$root/tests/sim/gui"
[[ -x "$build/bloodstudio-luau" ]] || { echo "Run make luau first" >&2; exit 2; }
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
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
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; cp "$tmp"/a/*.png "$1/"; fi
echo "play screens test passed"
