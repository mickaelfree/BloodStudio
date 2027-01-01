#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build convbench in its own workspace, beside a copy of studio/convert.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
space="$root/build/convert-tests"
mkdir -p "$space/convert" "$space/convbench"
rm -f "$space"/convert/*.blood "$space"/convbench/*.blood
cp "$root"/studio/convert/*.blood "$space/convert/"
rm -f "$space"/convert/*_tests.blood
cp "$root"/tests/convert/bench/*.blood "$space/convbench/"
printf 'Workspace {\n    members: ["convert", "convbench"]\n    toolchain: "0.0.29"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check >/dev/null
blood build --release convbench.main --opt 2 -o "$root/build/convbench" >/dev/null
