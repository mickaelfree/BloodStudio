#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Exercise the studio command on real folders, then reopen the place with Lune.
set -euo pipefail
studio="$(realpath "$1")"
root="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

"$studio" new "$tmp/Demo" >/dev/null
for game in "$tmp/Demo" "$root"/games/*/; do
  name="$(sed -n 's/^name //p' "$game/studio.game")"
  "$studio" check "$game" >/dev/null
  "$studio" build "$game" | tee "$tmp/one.json"
  "$studio" build "$game" >"$tmp/two.json"
  cmp "$tmp/one.json" "$tmp/two.json"
  "$studio" test "$game" >/dev/null
  if command -v lune >/dev/null; then
    lune run "$root/tests/studio_place.luau" "$game/build/$name.rbxlx"
  else
    echo "lune is missing, place not reopened: run make tools"
  fi
done

# Failures must stop an agent: bad sources and failing rules exit with 2.
expect_two() { local code=0; "$@" >/dev/null || code=$?; test "$code" -eq 2; }
sed -i 's/won(5)/won(1)/' "$tmp/Demo/tests/rules_tests.blood"
expect_two "$studio" test "$tmp/Demo"
echo 'add Broken' >"$tmp/Demo/maps/Bad.scene"
expect_two "$studio" build "$tmp/Demo"
expect_two "$studio" new "$tmp/Demo"

"$studio" swarm "$root"
echo "studio smoke test passed"
