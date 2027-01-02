#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the test player, with the screen part of the simulator: the one of `studio proof`.
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"
cp "$("$root/build/studio" proof helper simplayer | tail -1)" "$root/build/guiplayer"
