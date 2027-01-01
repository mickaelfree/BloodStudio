#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the test helper in its own workspace, beside a copy of studio/sim.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
space="$root/build/sim-tests"
mkdir -p "$space/sim" "$space/player"
rm -f "$space"/sim/*.blood "$space"/player/*.blood
cp "$root"/studio/sim/*.blood "$space/sim/"
cp "$root"/tests/sim/player/*.blood "$space/player/"
# The tests that start real programs need the package proof: they run in studio/.
rm -f "$space"/sim/*_tests.blood
printf 'Package {\n    name: "sim"\n    caps: []\n}\n' >"$space/sim/package.blood"
printf 'Workspace {\n    members: ["sim", "player"]\n    toolchain: "0.0.29"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check >/dev/null
blood build --release simplayer.main --opt 2 -o "$root/build/simplayer" >/dev/null
