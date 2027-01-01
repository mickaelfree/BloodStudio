#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Check and build studio/ux as build/bloodstudio-ux, then prove it on small games.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
cd "$root/studio"
said="$(mktemp)"
trap 'rm -f "$said"' EXIT
said() { "$@" >"$said" 2>&1 || { cat "$said" >&2; exit 1; }; }
said blood check ux
said blood build --release ux.main --opt 3 -o "$root/build/bloodstudio-ux"
said blood lint ux
said blood test ux --timeout 90
