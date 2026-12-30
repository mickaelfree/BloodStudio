#!/usr/bin/env bash
# Install pinned Rojo 7.7.1 and Lune 0.11.2 into a private directory.
# Prints the directory to add to PATH on stdout. Logs go to stderr.
set -euo pipefail

rojo_version=7.7.1
lune_version=0.11.2
dest=${1:-}

os=$(uname -s)
arch=$(uname -m)
case "$os-$arch" in
  Linux-x86_64)
    platform=linux; arch_name=x86_64
    rojo_digest=00feb4fa0829a1dd72b49df2639da519a352bfe13cadcd83969e2ba2bb5693c4
    lune_digest=319d7ffaca3a0c18ce3bea918f05a9c4d92baec66b9dde4b497d528bdead6b7e ;;
  Linux-aarch64|Linux-arm64)
    platform=linux; arch_name=aarch64
    rojo_digest=7190d4bcfd95b4d6d37d8c0837f4a52acaec096cdf10417918559d26535dcf77
    lune_digest=54cddb21812ef229769036b63ddd69ab1fecdc66f72ee1559f5c7874bf2ec33a ;;
  Darwin-x86_64)
    platform=macos; arch_name=x86_64
    rojo_digest=e69796edea5a0f28d5092e78b901024762b495238fce93c7015289926a9762a2
    lune_digest=6cc504d9910ec77f0c5b06bfe3d0a3bbf0d68220115eb8a84418ec0d0f71988a ;;
  Darwin-arm64)
    platform=macos; arch_name=aarch64
    rojo_digest=a702659940f6ca061a62df34aa0002ff024aa264efb859007ba890e9524753a4
    lune_digest=36f4fddf552d1f18d33dfde431085a57a849f4f76b400dcaeca4d81a95557593 ;;
  *) echo "Expected Linux or macOS on x86_64 or arm64." >&2; exit 2 ;;
esac

for cmd in curl unzip sha256sum; do
  command -v "$cmd" >/dev/null || { echo "Missing $cmd" >&2; exit 2; }
done

if [[ -z "$dest" ]]; then
  dest=$(mktemp -d "${RUNNER_TEMP:-${TMPDIR:-/tmp}}/bloodstudio-tools.XXXXXXXX")
else
  mkdir -p "$dest"
  dest=$(cd "$dest" && pwd)
fi

fetch() {
  local name=$1 url=$2 digest=$3
  local archive="$dest/$name"
  if [[ -x "$dest/${name%%-*}" ]] && [[ "$name" == rojo-* || "$name" == lune-* ]]; then
    :
  fi
  curl --proto '=https' --proto-redir '=https' -fLsS --retry 3 -o "$archive" "$url"
  printf '%s  %s\n' "$digest" "$archive" | sha256sum -c - >&2
  unzip -qo "$archive" -d "$dest"
  rm -f -- "$archive"
}

need_rojo=1
need_lune=1
if [[ -x "$dest/rojo" ]] && "$dest/rojo" --version 2>/dev/null | grep -q "$rojo_version"; then
  need_rojo=0
fi
if [[ -x "$dest/lune" ]] && "$dest/lune" --version 2>/dev/null | grep -q "$lune_version"; then
  need_lune=0
fi

if [[ $need_rojo -eq 1 ]]; then
  fetch "rojo-$rojo_version-$platform-$arch_name.zip" \
    "https://github.com/rojo-rbx/rojo/releases/download/v$rojo_version/rojo-$rojo_version-$platform-$arch_name.zip" \
    "$rojo_digest"
  chmod +x "$dest/rojo"
fi
if [[ $need_lune -eq 1 ]]; then
  fetch "lune-$lune_version-$platform-$arch_name.zip" \
    "https://github.com/lune-org/lune/releases/download/v$lune_version/lune-$lune_version-$platform-$arch_name.zip" \
    "$lune_digest"
  chmod +x "$dest/lune"
fi

rojo_actual=$("$dest/rojo" --version)
lune_actual=$("$dest/lune" --version)
echo "$rojo_actual" >&2
echo "$lune_actual" >&2
[[ "$rojo_actual" == *"$rojo_version"* ]]
[[ "$lune_actual" == *"$lune_version"* ]]
printf '%s\n' "$dest"
