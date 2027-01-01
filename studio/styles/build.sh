#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the command of the styles alone, in its own workspace.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
space="$root/build/styles-space"
mkdir -p "$space/ui" "$space/styles"
rm -f "$space"/ui/*.blood "$space"/styles/*.blood
cp "$root"/studio/ui/*.blood "$space/ui/"
cp "$root"/studio/styles/*.blood "$space/styles/"
printf 'Workspace {\n    members: ["ui", "styles"]\n    toolchain: "0.0.29"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check && blood lint && blood test
blood build --release styles.main --opt 3 -o "$root/build/styles"
