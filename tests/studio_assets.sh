#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Shapes and pictures of a game. With --probe, only build the program that
# tries files. Nothing here can reach Roblox.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.26}"

# The probe needs a workspace of its own, outside studio/.
build="$root/build/mesh-test"
mkdir -p "$build"
rm -rf "${build:?}/mesh" "${build:?}/probe"
cp -r "$root/studio/mesh" "$build/mesh"
mv "$build/mesh/probe" "$build/probe"
printf 'Workspace {\n    members: ["probe", "mesh"]\n    toolchain: "0.0.26"\n}\n' > "$build/workspace.blood"
cp "$root/studio/package.lock" "$build/package.lock"
(cd "$build" && blood build --release probe.main --opt 3 -o probe-bin >&2)
[[ "${1:-}" != --probe ]] || exit 0

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
"$build/probe-bin" --make "$work"
"$build/probe-bin" "$work"/*.mesh
"$build/probe-bin" --speed
