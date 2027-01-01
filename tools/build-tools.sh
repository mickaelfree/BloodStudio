#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the commands that have their own program, two at a time.
# Usage: bash tools/build-tools.sh [NAME…]
set -euo pipefail
cd "$(dirname "$0")/../studio"
export PATH="$HOME/.blood-studio/bin:$PATH"
mkdir -p ../build
[[ $# -gt 0 ]] || set -- robot judge find balance theme stats film proof ops mcp vm clip paint pixel replay desk variant compat texture world lang plugin pack ways
# `theme` is also a part of `studio game`: its program is a package of its own.
printf '%s\n' "$@" | xargs -P2 -I{} sh -c 'pkg={}; [ $pkg != theme ] || pkg=theme_cli; exec blood build --release $pkg.main --opt 2 -o ../build/bloodstudio-{}'
