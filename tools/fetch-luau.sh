#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Download the pinned Luau sources. `bloodstudio-outils luau` checks their digest.
set -euo pipefail
target="$1"
[[ -d "$target/luau" ]] && exit 0
revision=a00f0eb849499ad604bdab700d1cd259e004e2df
mkdir -p "$(dirname "$target")"
tmp="$(mktemp -d "$(dirname "$target")/luau.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
curl -fsSL --retry 3 -o "$tmp/source.tgz" "https://codeload.github.com/rustudio-org/rustudio/tar.gz/$revision"
tar -xzf "$tmp/source.tgz" -C "$tmp" "rustudio-$revision/vendor/luau0-src"
mv "$tmp/rustudio-$revision/vendor/luau0-src" "$target"
