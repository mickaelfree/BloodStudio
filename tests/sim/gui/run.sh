#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Where the elements of a screen are, without a window. Same play, same bytes.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../../.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$PATH"
bash "$here/build.sh"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
play() { # CASES RESULT
  mkdir -p "$2.game"
  cp "$here/tree.txt" "$2.game/"
  cp "$1" "$2.game/parts.txt"
  "$root/build/guiplayer" build "$2.game" "$here/Screens.play" >"$2.luau"
  "$root/build/bloodstudio-luau" --game <"$2.luau" >/dev/null 2>"$2" || { tail -5 "$2" >&2; exit 1; }
}
play "$here/cases.luau" "$tmp/a"
play "$here/cases.luau" "$tmp/b"
cmp "$tmp/a" "$tmp/b"
if grep -E '^(FAIL|@error)|output truncated' "$tmp/a" >&2; then exit 1; fi
grep -E '^checks [1-9][0-9]+ failed 0$' "$tmp/a"
grep -q '^@end 0 ' "$tmp/a"

# 2000 elements: 200 answers when nothing moves, when one text changes and when
# a panel moves. The limit is 5 ms each, start of the game included.
for kind in none text move; do
  { echo "local SPEED_KIND, SPEED_TURNS = \"$kind\", 200"; cat "$here/speed.luau"; } >"$tmp/$kind.luau.part"
  TIMEFORMAT=%U
  spent="$( { time play "$tmp/$kind.luau.part" "$tmp/$kind"; } 2>&1 )"
  grep -qE '^elements 19[0-9]{2} turns 200$' "$tmp/$kind"
  awk -v s="$spent" -v k="$kind" 'BEGIN { printf "200 answers, %s: %.2f s\n", k, s; exit !(s < 1.0) }'
done
echo "screen test passed"
