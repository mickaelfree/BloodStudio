#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the command of the styles alone, in its own workspace: `find` also uses
# this package, and a package used by another has no program of its own. The
# tests need the programs of build/: they run from studio/, after this.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
space="$root/build/styles-space"
mkdir -p "$space/ui" "$space/styles"
rm -f "$space"/ui/*.blood "$space"/styles/*.blood
cp "$root"/studio/ui/*.blood "$space/ui/"
cp "$root"/studio/styles/*.blood "$space/styles/"
mkdir -p "$space/noted"
cp "$root"/studio/journal/noted/*.blood "$space/noted/"
rm -f "$space"/styles/*_tests.blood
sed -i '/^    test_/d' "$space/styles/package.blood" "$space/ui/package.blood"
rm -f "$space"/ui/*_tests.blood
printf 'Workspace {\n    members: ["ui", "noted", "styles"]\n    toolchain: "0.0.29"\n}\n' >"$space/workspace.blood"
cd "$space"
blood check && blood lint
blood build --release styles.main --opt 3 -o "$root/build/styles"
