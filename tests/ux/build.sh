#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Check and build studio/ux in a workspace of its own, as build/bloodstudio-ux.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.26}"
space="$root/build/ux-space"
rm -rf "$space"
mkdir -p "$space"
cp -r "$root/studio/ux" "$space/ux"
printf 'Workspace {\n    members: ["ux"]\n    toolchain: "0.0.26"\n}\n' >"$space/workspace.blood"
cd "$space"
said() { "$@" >"$space/said" 2>&1 || { cat "$space/said" >&2; exit 1; }; }
said blood check
said blood lint
said blood test
said blood build --release ux.main --opt 3 -o "$root/build/bloodstudio-ux"
