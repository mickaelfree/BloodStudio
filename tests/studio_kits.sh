#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Every kit in a new game and in an invented existing game: alone, together,
# twice, against cheaters and with a data store that fails. See kits/tests.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$root/build/tools:$PATH"
studio="$root/build/studio"
cases="$root/kits/tests"
test -x "$studio" -a -x "$root/build/bloodstudio-luau" || { echo "build/studio is missing: run make game-tools" >&2; exit 1; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $1" >&2; test ! -f "${2:-}" || cut -c1-1500 "$2" >&2; exit 1; }
# `run WHAT …` runs studio and keeps its answer in $out.
run() { local what="$1"; shift; "$studio" "$@" >"$out" || stop "$what" "$out"; }
refused() { local want="$1" code=0; shift; "$studio" "$@" >"$out" || code=$?; [[ $code -eq 2 ]] && grep -q -- "$want" "$out" || stop "expected a refusal: $want" "$out"; }
sum() { (cd "$1" && find . -path ./build -prune -o -type f -print0 | sort -z | xargs -0 sha256sum); }

# The existing game: its own scripts, score, map and screen, as a Roblox file.
"$studio" new "$tmp/Seed" >/dev/null
"$studio" build "$tmp/Seed" >/dev/null
game() { # new|old DIR
  if [[ $1 == new ]]; then "$studio" new "$2" >/dev/null; else
    "$studio" import "$tmp/Seed/build/Seed.rbxl" "$2" >/dev/null
    mkdir "$2/play"; cp "$tmp/Seed/play/Win.play" "$2/play/"
  fi
}

# The kits, added one after the other, twice. The game keeps its own play.
added() { # new|old NAME KIT…
  local kind="$1" name="$2" dir="$tmp/$1_$2" out="$tmp/$1_$2.json" kit; shift 2
  game "$kind" "$dir"
  for kit in "$@"; do run "$dir add $kit" add "$dir" "$kit"; done
  sum "$dir" >"$dir.sum"
  for kit in "$@"; do run "$dir add $kit again" add "$dir" "$kit"; grep -q '"added":\[\],"files":\[\]' "$out" || stop "$dir: $kit was added twice" "$out"; done
  sum "$dir" | cmp - "$dir.sum" || stop "$dir: adding twice changed the game"
  run "$dir build" build "$dir"; cp "$out" "$out.1"
  run "$dir build" build "$dir"; cmp "$out" "$out.1" || stop "$dir: two builds differ"
  run "$dir play" play "$dir"; cp "$out" "$out.1"
  run "$dir play" play "$dir"; cmp "$out" "$out.1" || stop "$dir: two plays differ"
  if command -v lune >/dev/null; then lune run "$root/tests/studio_place.luau" "$dir/build/$(basename "$dir").rbxl" >/dev/null || stop "$dir: the place does not open"; else echo "SKIPPED: lune is missing, places not reopened"; fi
  echo "ok   $(basename "$dir")"
}

# One folder of kits/tests: its cheaters and its plays replace those of the kits.
tried() { # new|old CASE
  local dir="$tmp/$1_try_$2" out="$tmp/$1_try_$2.json" kit
  game "$1" "$dir"
  for kit in $(cat "$cases/$2/kits"); do run "$dir add $kit" add "$dir" "$kit"; done
  rm -f "$dir"/play/*
  cp -r "$cases"/common/* "$dir/"
  cp -r "$cases/$2"/* "$dir/"
  run "$dir play" play "$dir"
  echo "ok   $(basename "$dir"): $(grep -o '"passed":\[[^]]*\]' "$out" | grep -o '","\|\["' | wc -l) checks"
}

kits=(); for file in "$root"/kits/*/kit.txt; do kits+=("$(basename "$(dirname "$file")")"); done
jobs=()
# One play at a time for each core: a play has three seconds on the clock.
room() { while (($(jobs -rp | wc -l) >= $(nproc))); do sleep 0.05; done; }
for kind in new old; do
  for kit in "${kits[@]}"; do room; added $kind "$kit" "$kit" & jobs+=($!); done
  room; added $kind all "${kits[@]}" & jobs+=($!)
  for list in "$cases"/*/kits; do room; tried $kind "$(basename "$(dirname "$list")")" & jobs+=($!); done
done
bad=0
for job in "${jobs[@]}"; do wait "$job" || bad=1; done
test "$bad" -eq 0

# A name of the game is never taken, and a refusal changes nothing.
out="$tmp/out.json"
game new "$tmp/Taken"
refused 'unknown kit cars' add "$tmp/Taken" cars
mkdir "$tmp/Taken/code/server/mine"
printf '//! luau\nnamespace mine\n\npub fn main() {\n    print("mine")\n}\n' >"$tmp/Taken/code/server/mine/Sauvegarde.blood"
sum "$tmp/Taken" >"$tmp/before"
refused 'mine/Sauvegarde.blood already uses' add "$tmp/Taken" sauvegarde
sum "$tmp/Taken" | cmp - "$tmp/before" || stop "a refused kit changed the game"
game old "$tmp/OldTaken"
echo 'print("mine")' >"$tmp/OldTaken/src/ServerScriptService/Demandes.server.luau"
refused 'already has ServerScriptService/Demandes' add "$tmp/OldTaken" sauvegarde

# ProcessReceipt belongs to one script. A comment about it is not a use.
echo '-- ProcessReceipt is not used here' >"$tmp/OldTaken/src/ServerScriptService/Demandes.server.luau"
mv "$tmp/OldTaken/src/ServerScriptService/Demandes.server.luau" "$tmp/OldTaken/src/ServerScriptService/Sales.server.luau"
run "add beside a comment" add "$tmp/OldTaken" sauvegarde
echo 'game:GetService("MarketplaceService").ProcessReceipt = function() end' >"$tmp/OldTaken/src/ServerScriptService/Sales.server.luau"
sum "$tmp/OldTaken" >"$tmp/before"
refused 'Sales.server.luau already uses ProcessReceipt' add "$tmp/OldTaken" produits
sum "$tmp/OldTaken" | cmp - "$tmp/before" || stop "a refused kit changed the existing game"

# What the owner changed or deleted is not brought back. The list names every kit.
run "add to keep" add "$tmp/OldTaken" monnaie
echo '// mine' >>"$tmp/OldTaken/code/shared/MonnaieSettings.blood"
rm "$tmp/OldTaken/play/Monnaie.play"
sum "$tmp/OldTaken" >"$tmp/before"
run "add again" add "$tmp/OldTaken" monnaie
sum "$tmp/OldTaken" | cmp - "$tmp/before" || stop "adding again changed the owner's files"
run "list" add "$tmp/OldTaken"
for kit in "${kits[@]}"; do grep -q "\"name\":\"$kit\"" "$out" || stop "the list forgets $kit" "$out"; done

# A mistake in exact Blood gives its file and line, in both kinds of game.
for dir in "$tmp/Taken" "$tmp/OldTaken"; do
  mkdir -p "$dir/code/client"
  printf '//! luau\nnamespace bad\n\npub fn main() {\n    let = 1\n}\n' >"$dir/code/client/Bad.blood"
  refused '"path":"code/client/Bad.blood","message":"line 5: ' check "$dir"
done
echo "studio kits test passed"
