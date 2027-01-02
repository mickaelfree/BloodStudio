#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Game sounds: measures of all of them, same bytes twice, the page to choose
# from, the choice read back, and the kit's list. Nobody listens here.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
audio="$root/build/bloodstudio-audio"
studio="$root/build/studio"
test -x "$audio" -a -x "$studio" || { echo "build/bloodstudio-audio is missing: run make studio" >&2; exit 1; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $1" >&2; test ! -f "${2:-}" || tail -n 30 "$2" | cut -c1-600 >&2; exit 1; }

# The slow part, beside the rest.
"$audio" judge >"$tmp/judge" & judge=$!

# The kit names exactly the sounds of the catalog, loops included.
"$audio" list >"$tmp/list"
settings="$root/kits/sons/code/shared/SonsSettings.blood"
cut -f1 "$tmp/list" | sort >"$tmp/names"
sed -n 's/^ *\([a-z_]*\): \[\],$/\1/p' "$settings" | sort >"$tmp/kit"
# The kit is not in the files of the audio tool: until these groups are written in
# it, they may be missing, all together, and this test says so. Nothing else may.
new='^(ambiance|partie|objets|musique|grand)_|^armes_(pistolet|elan|rafale|arret)$|^pas_(neige|tissu|chute)$|^interface_(survol|achat)$'
waiting=0
if ! cmp -s "$tmp/kit" "$tmp/names"; then
  grep -vE "$new" "$tmp/names" | cmp - "$tmp/kit" || stop "the kit and the catalog do not name the same sounds"
  waiting=$(grep -cE "$new" "$tmp/names")
fi
grep -P '\tboucle\t' "$tmp/list" | cut -f1 | sort >"$tmp/loops"
if [[ $waiting -gt 0 ]]; then grep -vE "$new" "$tmp/loops" >"$tmp/l" && mv "$tmp/l" "$tmp/loops"; fi
sed -n 's/^ *\([a-z]*_[a-z]*\): true,$/\1/p' "$settings" | sort | cmp - "$tmp/loops" || stop "the kit and the catalog do not name the same loops"
if [[ $waiting -gt 0 ]]; then echo "WAIT the kit does not name $waiting sounds of the catalog yet: no game can play them"; fi
echo "ok   kit and catalog: $(wc -l <"$tmp/kit") sounds of $(wc -l <"$tmp/names")"

# The page: twice the same, alone, without network, with three takes each.
"$studio" new "$tmp/Game" >/dev/null
page="$tmp/Game/build/sons.html"
"$audio" sons "$tmp/Game" orbe pas >"$tmp/out" || stop "sons" "$tmp/out"
cp "$page" "$tmp/first.html"
"$audio" sons "$tmp/Game" orbe pas >/dev/null
cmp "$page" "$tmp/first.html" || stop "two pages differ"
[[ $(grep -o '"son":"UklGR' "$page" | wc -l) -eq 45 && $(grep -o '"image":"iVBOR' "$page" | wc -l) -eq 45 ]] || stop "the page does not hold 15 sounds in 3 takes"
if grep -qE 'https?://|src="[^d]|<link|import ' "$page"; then stop "the page calls something outside"; fi
echo "ok   page"

# The choice: three files for a kept take, none for a refused one, old files gone.
printf 'orbe_charge 2\npas_bois 1\n' >"$tmp/Game/sons.txt"
"$audio" sons "$tmp/Game" orbe >/dev/null
[[ $(ls "$tmp/Game/build/sons" | wc -l) -eq 6 ]] || stop "expected six files"
"$audio" sound --name orbe_charge --take 2 --variant 3 --out "$tmp/one.wav" >/dev/null
cmp "$tmp/one.wav" "$tmp/Game/build/sons/orbe_charge_3.wav" || stop "not the chosen take"
grep -q '"nom":"orbe_charge".*"choix":2' "$page" || stop "the page forgot the choice"
# Six variants when they are asked for, each one different, and levels held.
printf 'orbe_charge 2\npas_bois 1 6\n' >"$tmp/Game/sons.txt"
"$audio" sons "$tmp/Game" orbe >/dev/null
[[ $(ls "$tmp/Game/build/sons" | wc -l) -eq 9 && $(sha256sum "$tmp/Game/build/sons/"pas_bois_* | cut -d' ' -f1 | sort -u | wc -l) -eq 6 ]] || stop "expected six different steps"
"$audio" levels "$tmp/Game/build/sons" >"$tmp/out" || stop "a file is not at its level" "$tmp/out"
printf 'orbe_charge aucune\npas_bois 1\n' >"$tmp/Game/sons.txt"
"$audio" sons "$tmp/Game" orbe >/dev/null
[[ $(ls "$tmp/Game/build/sons" | wc -l) -eq 3 ]] || stop "a refused sound kept its files"
printf 'orbe_charge 9\n' >"$tmp/Game/sons.txt"
if "$audio" sons "$tmp/Game" orbe >"$tmp/out" 2>&1; then stop "a wrong choice was accepted"; fi
grep -q 'sons.txt line 1' "$tmp/out" || stop "the mistake has no line" "$tmp/out"
rm "$tmp/Game/sons.txt"
"$studio" check "$tmp/Game" >"$tmp/out" || stop "the game no longer builds" "$tmp/out"
echo "ok   choice"

wait "$judge" || stop "a sound has a defect" "$tmp/judge"
echo "ok   $(tail -n 1 "$tmp/judge")"
echo "studio sons test passed"
