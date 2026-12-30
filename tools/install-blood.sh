#!/usr/bin/env bash
# Install one immutable Blood release into a new private directory on Linux.
# Prints the directory to add to PATH on stdout. All logs go to stderr.
set -euo pipefail

version=0.0.26
case "$(uname -s)-$(uname -m)" in
  Linux-x86_64)
    arch=x86_64
    digest=48d8559540831112ae35d5699db990eec5176566eee8e3ac29505fd34e62c1e6 ;;
  Linux-aarch64|Linux-arm64)
    arch=arm64
    digest=5dfb7513c951b806aa32caf6c2bfedefd07e509571634624f5f27062ad219870 ;;
  *) echo "Expected Linux x86_64 or arm64." >&2; exit 2 ;;
esac
for cmd in clang ld.lld tar sha256sum; do
  command -v "$cmd" >/dev/null || { echo "Missing $cmd" >&2; exit 2; }
done
archive="blood-$version-linux-$arch.tar.gz"
dest=$(mktemp -d "${RUNNER_TEMP:-${TMPDIR:-/tmp}}/blood-$version.XXXXXXXX")
trap 'rm -rf -- "$dest"' EXIT
if [[ $# -eq 1 ]]; then
  src=$1
elif [[ $# -eq 0 ]]; then
  src="$dest/$archive"
  curl --proto '=https' --proto-redir '=https' -fLsS --retry 3 -o "$src" \
    "https://github.com/anomalyco/blood/releases/download/v$version/$archive"
else
  echo "Usage: $0 [local-archive.tar.gz]" >&2
  exit 2
fi
printf '%s  %s\n' "$digest" "$src" | sha256sum -c - >&2
tar -xzf "$src" -C "$dest" --no-same-owner
[[ -x "$dest/blood" && -s "$dest/std-store/sysroot.k2" ]]
actual=$(cd "$dest" && ./blood --version)
echo "$actual" >&2
[[ "$actual" == "blood $version" || "$actual" == "blood $version "* ]]
if [[ $# -eq 0 ]]; then rm -- "$src"; fi
trap - EXIT
printf '%s\n' "$dest"
