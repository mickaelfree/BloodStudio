#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Prepare one Ubuntu cloud machine for an agent. Safe to run again.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
home="$HOME/.blood-studio"
sudo=""
if [[ $(id -u) -ne 0 ]]; then sudo=sudo; fi

# An unrelated package source may be unreachable. The install below still
# fails if a package we need is missing.
$sudo apt-get update -qq || echo "Some package sources could not be refreshed." >&2
$sudo env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
  clang g++ curl lld make ffmpeg pkg-config unzip libpng-dev libpango1.0-dev libgtk-4-dev \
  libgtksourceview-5-dev libcurl4-openssl-dev libjansson-dev libsoup-3.0-dev \
  xvfb xauth libepoxy-dev libegl-dev libgl1-mesa-dri libwayland-dev libwayland-bin wayland-protocols adwaita-icon-theme >/dev/null

mkdir -p "$home"
if ! "$home/bin/blood" --version 2>/dev/null | grep -q '^blood 0\.0\.29'; then
  toolchain="$(TMPDIR="$home" RUNNER_TEMP= bash "$root/tools/install-blood.sh")"
  ln -sfn "$toolchain" "$home/bin"
fi
export PATH="$home/bin:$PATH"
bash "$root/tools/fetch-luau.sh" "$home/luau0-src"
make -C "$root" tools fetch
echo "Ready. Add to PATH: $home/bin:$root/build/tools"
