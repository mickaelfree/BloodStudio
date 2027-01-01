#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# `studio stats`: its tests, in Blood, then the way there through `studio`.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="$HOME/.blood-studio/bin:$PATH"
bash tools/build-tools.sh stats
(cd studio && blood test stats)
# This game has no place yet: nothing is asked.
code=0; told="$(env -u ROBLOX_API_KEY STUDIO_ROBLOX_URL=http://127.0.0.1:9 build/studio stats games/CoinRush)" || code=$?
[[ $code -eq 2 && "$told" == *"Place ID"* ]] || { echo "studio does not reach studio stats: $told" >&2; exit 1; }
echo "studio stats: ok (fake Roblox only, the real one was not tried)"
