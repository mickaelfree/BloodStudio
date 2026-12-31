#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Draws invented places with studio/render. With --tools, only builds the
# programs. Nothing here can reach Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.26}"

# The makers of places live in tests/, outside studio/, so they need a workspace.
build="$root/build/render-test"
# Copies, never links: this folder is emptied each time.
[[ ! -L "$build" ]] || { echo "$build must not be a link" >&2; exit 1; }
rm -rf "${build:?}/src"
mkdir -p "$build/src/vendor"
for name in rbxl mesh render vendor/lz4; do cp -r "$root/studio/$name" "$build/src/$name"; done
cp -r "$root/tests/render/scenes" "$build/src/scenes"
printf 'Workspace {\n    members: ["rbxl", "mesh", "render", "scenes", "vendor/lz4"]\n    toolchain: "0.0.26"\n}\n' > "$build/src/workspace.blood"
cp "$root/studio/package.lock" "$build/src/package.lock"
(cd "$build/src" && blood build --release render.main --opt 3 -o ../render-bin >&2 && blood build --release scenes.main --opt 3 -o ../scenes-bin >&2)
[[ "${1:-}" != --tools ]] || exit 0
