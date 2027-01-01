#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build the command of the styles alone. `studio proof build` gives the package a
# workspace with every package that it holds: a list written here went out of date.
set -euo pipefail
cd "$(dirname "$0")/../.."
export PATH="$HOME/.blood-studio/bin:$PATH"
mkdir -p build
test -x build/bloodstudio-proof || (cd studio && blood build --release proof.main --opt 2 -o ../build/bloodstudio-proof)
exec build/bloodstudio-proof build styles
