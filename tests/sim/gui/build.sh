#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the test player in its own workspace, with the screen part of the simulator.
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"
export BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
space="$root/build/gui-tests"
mkdir -p "$space/sim" "$space/player"
rm -f "$space"/sim/*.blood "$space"/player/*.blood
cp "$root"/studio/sim/*.blood "$space/sim/"
cp "$root"/tests/sim/player/*.blood "$space/player/"
rm -f "$space"/sim/*_tests.blood # they start real programs, with the package proof
printf 'Package {\n    name: "sim"\n    caps: []\n}\n' >"$space/sim/package.blood"
printf 'Workspace {\n    members: ["sim", "player"]\n    toolchain: "0.0.29"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check >/dev/null
blood build --release simplayer.main --opt 2 -o "$root/build/guiplayer" >/dev/null
