#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the command of the styles alone. `find` also uses this package, and a package used by
# another has no program of its own: `studio proof build` gives it a workspace with every
# package that the package.blood files name, whatever they come to read.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
(cd "$root/studio" && blood check && blood lint ui && blood lint styles)
[[ -x "$root/build/bloodstudio-proof" ]] || bash "$root/tools/build-tools.sh" proof
"$root/build/bloodstudio-proof" build styles
