#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the test window with the files of the editor that draw the screens.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../../../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
bash "$here/../build.sh"
space="$root/build/gui-window"
rm -rf "$space"
mkdir -p "$space/window"
cp -r "$root"/studio/{sim,terrain,rbxl,rbxlx} "$root"/studio/vendor/{lz4,xml} "$space/"
find "$space" -name '*_tests.blood' -delete # they start real programs, with the package proof
rm -rf "$space/terrain/cli" "$space/terrain/jeu"
sed -i '/test_deps/,$d' "$space/terrain/package.blood"; echo '}' >>"$space/terrain/package.blood"
printf 'Package {\n    name: "sim"\n    caps: [.Fs]\n    deps: [Dep { name: "terrain" }]\n}\n' >"$space/sim/package.blood"
cp -r "$root/studio/mesh" "$root/studio/panels" "$space/"
cp "$root/studio/package.lock" "$space/"
rm -rf "$space/mesh/probe"
cp "$here/main.blood" "$here/try.c" "$space/window/"
cp "$root"/studio/native/{play_gui.h,paint.c,depth_clip.h,binary_faces.h} "$space/window/"
list() { pkg-config "$1" gtk4 | tr ' ' '\n' | sed "s/^-l//; /^$/d; s/.*/\"&\"/" | paste -sd, ; }
sed "s|@INCLUDES@|[$(list --cflags-only-I)]|; s|@LIBS@|[$(list --libs-only-l)]|" "$here/package.blood.in" >"$space/window/package.blood"
printf 'Workspace {\n    members: ["sim", "terrain", "rbxl", "rbxlx", "lz4", "xml", "mesh", "panels", "window"]\n    toolchain: "0.0.29"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check >/dev/null
blood test panels --engine native --release >/dev/null
blood build --release native_editor.main --opt 2 -o "$root/build/guiwindow" >/dev/null
