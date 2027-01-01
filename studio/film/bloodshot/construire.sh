#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds build/bloodstudio-montage: the montage of `studio film` by Bloodshot.
# Optional: without it, `studio film` does its own montage.
#   bash studio/film/bloodshot/construire.sh [--paquets] [DOSSIER_BLOODSHOT]
# --paquets also installs what Ubuntu 24.04 needs. Nothing of Bloodshot enters
# this repository: its sources and its compiler stay in ~/.blood-studio/bloodshot.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../../.." && pwd)"
revision="$(tr -d '[:space:]' < "$here/REVISION")"
home="$HOME/.blood-studio"
wgpu=v29.0.1.1
wgpu_sha=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
packages=
if [[ "${1:-}" == --paquets ]]; then packages=1; shift; fi
shot="${1:-$home/bloodshot}"
say() { echo "bloodshot : $1" >&2; }
[[ "$(uname -sm)" == "Linux x86_64" ]] || { say "ce script connaît seulement Linux x86_64"; exit 1; }

if [[ -n "$packages" ]]; then
  sudo=""; [[ $(id -u) -eq 0 ]] || sudo=sudo
  # Clang 18 does not know #embed: Bloodshot needs 19 or later.
  $sudo env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends clang-19 lld-19 glslc fontconfig \
    libavcodec-dev libavformat-dev libavutil-dev libswscale-dev libavfilter-dev libglu1-mesa-dev mesa-vulkan-drivers libvulkan-dev \
    libharfbuzz-dev libfribidi-dev libicu-dev libfreetype-dev libxcb1-dev libxkbcommon-dev libwayland-dev fonts-noto-core fonts-dejavu-core fonts-liberation >/dev/null
fi

if [[ -z "${WGPU_HOME:-}" ]]; then
  export WGPU_HOME="$home/wgpu-29"
  if [[ ! -f "$WGPU_HOME/lib/libwgpu_native.a" ]]; then
    tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
    curl -fsSL --proto '=https' -o "$tmp/wgpu.zip" "https://github.com/gfx-rs/wgpu-native/releases/download/$wgpu/wgpu-linux-x86_64-release.zip"
    echo "$wgpu_sha  $tmp/wgpu.zip" | sha256sum -c - >/dev/null || { say "wgpu-native n'a pas l'empreinte attendue"; exit 1; }
    mkdir -p "$WGPU_HOME" && unzip -q -o "$tmp/wgpu.zip" -d "$WGPU_HOME"
  fi
fi

if [[ ! -d "$shot/.git" ]]; then
  mkdir -p "$shot"
  git -C "$shot" init -q
  git -C "$shot" remote add origin https://github.com/anomalyco/bloodshot
fi
git -C "$shot" cat-file -e "$revision^{commit}" 2>/dev/null || git -C "$shot" fetch -q --depth 1 origin "$revision"
if [[ "$(git -C "$shot" rev-parse HEAD 2>/dev/null)" != "$revision" ]]; then git -C "$shot" checkout -q --detach "$revision"; fi

cc="${BLOODSHOT_CC:-}"
if [[ -z "$cc" ]]; then
  for c in clang clang-22 clang-21 clang-20 clang-19; do
    command -v "$c" >/dev/null || continue
    if (( $("$c" -dumpversion | cut -d. -f1) >= 19 )); then cc="$c"; break; fi
  done
fi
[[ -n "$cc" ]] || { say "il faut Clang 19 ou plus récent : relancer avec --paquets"; exit 1; }
export BLOODSHOT_CC="$cc"
# The compiler of Bloodshot is not the one of Blood Studio.
unset BLOOD_TOOLCHAIN BLOOD_OFFLINE BLOOD_CC
cp "$here/montage.blood.in" "$shot/src/examples/flagship/studio_montage.blood"
cd "$shot"
./scripts/bloodshot setup --no-oidn >&2
./scripts/bloodshot build studio_montage >&2
mkdir -p "$root/build"
# Written beside, then renamed: a film that runs keeps its program.
install -m755 target/studio_montage "$root/build/.bloodstudio-montage.new"
mv -f "$root/build/.bloodstudio-montage.new" "$root/build/bloodstudio-montage"
say "build/bloodstudio-montage est prêt (révision ${revision:0:7})"
