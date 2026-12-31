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
  "$studio" play "$game" >"$tmp/one.json"
  "$studio" play "$game" >"$tmp/two.json"
  cmp "$tmp/one.json" "$tmp/two.json"
  if command -v lune >/dev/null; then
    lune run "$root/tests/studio_place.luau" "$game/build/$name.rbxlx"
  else
    echo "lune is missing, place not reopened: run make tools"
  fi
done

# One full production: valid pictures, sound, video, numbers and page. Twice the same bytes.
"$studio" make "$tmp/Demo" >"$tmp/one.json"
"$studio" make "$tmp/Demo" >"$tmp/two.json"
diff <(grep -o '"media":.*"metrics"' "$tmp/one.json") <(grep -o '"media":.*"metrics"' "$tmp/two.json")
media="$tmp/Demo/build/media"
size() { ffprobe -v error -select_streams v -show_entries stream=width,height -of csv=p=0 "$1"; }
test "$(size "$media/Thumbnail.png")" = 1920,1080
test "$(size "$media/Icon.png")" = 512,512
test "$(size "$media/Trailer.mp4")" = 1280,720
ffprobe -v error -select_streams a -show_entries stream=codec_name -of csv=p=0 "$media/Trailer.mp4" | grep -q aac
test -s "$media/Coin.wav"
grep -q 'YOU WIN' "$tmp/Demo/build/Demo.html"
grep -q '"plays_passed":1' "$tmp/Demo/build/metrics.json"

# Failures must stop an agent: bad sources and failing rules exit with 2.
expect_two() { local code=0; "$@" >/dev/null || code=$?; test "$code" -eq 2; }
sed -i 's/won(3)/won(1)/' "$tmp/Demo/tests/rules_tests.blood"
expect_two "$studio" test "$tmp/Demo"
echo 'expect-stat Ana Coins 9' >>"$tmp/Demo/play/Win.play"
expect_two "$studio" play "$tmp/Demo"
expect_two "$studio" make "$tmp/Demo"
echo 'Missing 0 0 0' >"$tmp/Demo/maps/Bad.place"
expect_two "$studio" check "$tmp/Demo"
rm "$tmp/Demo/maps/Bad.place"
echo 'add Broken' >"$tmp/Demo/maps/Bad.scene"
expect_two "$studio" build "$tmp/Demo"
expect_two "$studio" new "$tmp/Demo"

"$studio" swarm "$root"
echo "studio smoke test passed"
