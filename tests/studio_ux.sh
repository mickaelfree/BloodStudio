#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The check of the screens of a game: a game with every fault on purpose, one
# without any, then the kits and the example. Nothing is online.
# With an argument, the reports and their pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
here="$root/tests/ux"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.26}"
[[ -x "$build/studio" && -x "$build/bloodstudio-luau" ]] || { echo "Run make game-tools first" >&2; exit 2; }
command -v jq >/dev/null || { echo "jq is missing" >&2; exit 2; }
bash "$here/build.sh"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $*" >&2; exit 1; }
ux() { # GAME OUT
  "$build/bloodstudio-ux" "$1" --images "$2" >"$2.txt" || { cat "$2.txt" >&2; stop "ux $1"; }
}

for game in bad clean; do
  "$build/studio" new "$tmp/$game" >/dev/null
  rm "$tmp/$game"/ui/*
  cp -r "$here/$game/." "$tmp/$game/"
done
"$build/studio" new "$tmp/kits" >/dev/null
for kit in pets produits quotidien boutique; do "$build/studio" add "$tmp/kits" "$kit" >/dev/null; done
mkdir "$tmp/out"
jobs=()
for game in bad clean kits; do ux "$tmp/$game" "$tmp/out/$game" & jobs+=($!); done
ux "$root/games/CoinRush" "$tmp/out/CoinRush" & jobs+=($!)
ux "$tmp/bad" "$tmp/again" & jobs+=($!)
for job in "${jobs[@]}"; do wait "$job"; done

# Each fault is found, on its element.
count=0
while read -r code item; do
  jq -e --arg c "$code" --arg i "$item" '[.defauts[] | select(.code == $c) | select($i == "" or any(.elements[]; test("(^|/)" + $i + "$")))] | length > 0' \
    "$tmp/out/bad/rapport.json" >/dev/null || stop "not found: $code $item"
  count=$((count + 1))
done <"$here/bad.codes"
# A fault that the list does not know is not proved.
jq -r '.defauts[].code' "$tmp/out/bad/rapport.json" | sort -u >"$tmp/found"
cut -d' ' -f1 "$here/bad.codes" | sort -u | comm -13 - "$tmp/found" >"$tmp/more"
[[ ! -s "$tmp/more" ]] || stop "codes without a proof: $(tr '\n' ' ' <"$tmp/more")"
jq -e '.defauts == [] and .erreurs == [] and .complet' "$tmp/out/clean/rapport.json" >/dev/null || { cat "$tmp/out/clean.txt" >&2; stop "false alert"; }
jq -e '[.ecrans[] | select(.sorties != [])] | length == 1' "$tmp/out/clean/rapport.json" >/dev/null || stop "the menu of the clean game was not opened"
# Every menu of the kits is opened and closed.
jq -e '.complet and ([.ecrans[1:][] | select(.sorties != [])] | length) >= 4' "$tmp/out/kits/rapport.json" >/dev/null || stop "menus of the kits"
# Same game, same bytes.
diff -r "$tmp/out/bad" "$tmp/again" >/dev/null || stop "two reports differ"
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; cp -r "$tmp/out/." "$1/"; fi
echo "$count faults found, no false alert; kits: $(head -1 "$tmp/out/kits.txt")"
echo "studio ux test passed"
