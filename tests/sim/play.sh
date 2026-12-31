#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Play one file of one game: play.sh GAME PLAY RESULT. A script that Luau cannot
# read is replaced by an error, then the game is played again.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
"$root/build/simplayer" build "$1" "$2" >"$3.luau"
for _ in 1 2 3 4 5 6 7 8; do
  code=0
  "$root/build/bloodstudio-luau" --game <"$3.luau" >"$3.parts" 2>"$3" || code=$?
  grep -q '^Luau compile: ' "$3" || break
  "$root/build/simplayer" repair "$3.luau" "$3" >"$3.fixed"
  mv "$3.fixed" "$3.luau"
done
exit "$code"
