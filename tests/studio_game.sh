#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# A whole game from a fiche: two very different ones and the largest allowed.
# Same bytes twice, a place that opens, plays that pass, no serious UX fault,
# clear answers to a wrong fiche, and the changes of the owner kept.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$root/build/tools:$PATH"
studio="$root/build/studio"
fiches="$root/tests/game"
test -x "$studio" -a -x "$root/build/bloodstudio-luau" -a -x "$root/build/bloodstudio-ux" || { echo "build/studio is missing: run make game-tools" >&2; exit 1; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $1" >&2; test ! -f "${2:-}" || cut -c1-2500 "$2" >&2; exit 1; }
sum() { (cd "$1" && find . -type f -print0 | sort -z | xargs -0 sha256sum); }

made() { # NAME FICHE
  local dir="$tmp/$1" out="$tmp/$1.json"
  mkdir "$dir"
  "$studio" game "$2" "$dir/a" >"$out" || stop "$1: studio game" "$out"
  jq -e '.ok and ([.plays[] | select(.ok | not)] == []) and (.plays | length) >= 2' "$out" >/dev/null || stop "$1: a play fails" "$out"
  "$studio" game "$2" "$dir/b" >"$out.b" || stop "$1: studio game again" "$out.b"
  [[ "$1" != Largest ]] || words "$dir/a"
  cmp <(sum "$dir/a") <(sum "$dir/b") || stop "$1: the same fiche gives other bytes"
  grep -q "^sons" "$dir/a/studio.kits" || stop "$1: no sound"
  if command -v lune >/dev/null; then lune run "$root/tests/studio_place.luau" "$dir/a/build/$1.rbxl" >/dev/null || stop "$1: the place does not open"; else echo "SKIPPED: lune is missing, $1 not reopened"; fi
  "$studio" ux "$dir/a" --images "$dir/ux" >"$out.ux" || stop "$1: studio ux" "$out.ux"
  jq -e '.complet and ([.defauts[] | select(.niveau == "grave")] == [])' "$dir/ux/rapport.json" >/dev/null || stop "$1: a serious UX fault" "$out.ux"
  echo "ok   $1: $(jq '.plays | length' "$out") plays, $(jq -r '.files' "$out") files, $(jq '[.defauts[] | select(.niveau == "moyen")] | length' "$dir/ux/rapport.json") medium UX faults"
}

# The English words of the studio are still those of the kits.
words() {
  local file name
  for file in "$root"/kits/*/code/shared/*Settings.blood; do
    name="$1/code/shared/$(basename "$file")"
    test -f "$name" || continue
    diff <(grep -E '^        [A-Z][A-Za-z]*: "' "$file" | grep -v '^        Name:') <(grep -E '^        [A-Z][A-Za-z]*: "' "$name" | grep -v '^        Name:') >&2 || stop "$(basename "$file"): the words of studio/game/words.blood are old"
  done
}

# The largest fiche: eight zones of 25 objects, twenty items, six eggs, three
# moneys, and the longest names.
largest() {
  echo "nom Largest"; echo "genre simulateur"; echo "theme espace"
  echo "monnaie MonnaieTresTresTresLong1 depart 10"; echo "monnaie MonnaieTresTresTresLong2"; echo "monnaie MonnaieTresTresTresLong3"
  local z o
  for z in 1 2 3 4 5 6 7 8; do
    [[ $z == 1 ]] && echo "zone Zone tres tres longue 01" || echo "zone Zone tres tres longue 0$z prix $((z * 1000000))"
    for o in 1 2 3 4; do echo "  objet Objet tres tres long $z$o gain $((z * o)) coups $((o + 1)) nombre 5"; done
    echo "  objet Objet rare et long $z gain 1 MonnaieTresTresTresLong$((z % 2 + 2)) coups 9 nombre 5"
  done
  for z in $(seq 10 29); do echo "article Article tres tres long$z prix $((z * 1000)) MonnaieTresTresTresLong2 force $((z + 1))"; done
  for z in 1 2 3 4 5 6; do
    echo "oeuf Oeuf tres tres tres lon$z prix $((z * 100)) MonnaieTresTresTresLong3"
    for o in 1 2 3 4 5 6 7 8; do echo "  pet Pet tres tres tres lon$z$o chance $o bonus $((o * 10))"; done
  done
  echo "cadeau 1 2 3 4 5 6 7 8 9 10 11 12 13 14"
}
largest >"$tmp/Largest.fiche"

wrong() { # WHAT LINE EXPECTED TEXT
  local out="$tmp/wrong.json" code=0
  printf '%s\n' "$4" >"$tmp/Wrong.fiche"
  "$studio" game "$tmp/Wrong.fiche" "$tmp/Wrong" >"$out" || code=$?
  [[ $code -eq 2 ]] || stop "$1: accepted" "$out"
  jq -e --argjson line "$2" --arg want "$3" '(.ok | not) and ([.faults[] | select(.line == $line and (.expected | contains($want)) and .example != "" and .message != "")] != [])' "$out" >/dev/null || stop "$1: line $2 and $3 expected" "$out"
  test ! -e "$tmp/Wrong" || stop "$1: a wrong fiche wrote a game"
}
answers() {
  local head=$'nom Essai\ngenre simulateur\ntheme mine\nmonnaie Or\nzone Pré'
  wrong "a word close to the right one" 6 gain "$head"$'\n  objet Rocher gian 5'
  wrong "an unknown word" 7 article "$head"$'\n  objet Rocher gain 5\narticel Pioche prix 5 force 2'
  wrong "a price that is no number" 7 nombre "$head"$'\n  objet Rocher gain 5\narticle Pioche prix cher force 2'
  wrong "an unknown theme" 3 mine $'nom Essai\ngenre simulateur\ntheme lave\nmonnaie Or\nzone Pré\n  objet Rocher gain 5'
  wrong "no zone" 0 zone $'nom Essai\ngenre simulateur\ntheme mine\nmonnaie Or'
  "$studio" game >"$tmp/guide.txt" || stop "studio game alone" "$tmp/guide.txt"
  [[ $(wc -l <"$tmp/guide.txt") -le 60 ]] || stop "the guide is too long"
  echo "ok   a wrong fiche gives the line, the word and an example"
}

# The owner changes the fiche, a script and a sound, then makes the game again.
changed() {
  local dir="$tmp/changed" out="$tmp/changed.json"
  "$studio" game "$fiches/SweetSpace.fiche" "$dir" >"$out" || stop "changed: first time" "$out"
  echo "// mine" >>"$dir/code/client/RecolteScreen.blood"
  rm "$dir/sounds/Musique.sound"
  sed -i 's/prix 40/prix 45/' "$dir/studio.fiche"
  echo "cadeau 10 20" >>"$dir/studio.fiche"
  "$studio" game "$dir" >"$out" || stop "changed: again" "$out"
  jq -e '.ok and .kept == ["code/client/RecolteScreen.blood","sounds/Musique.sound"] and (.kits | contains(["quotidien"]))' "$out" >/dev/null || stop "changed: the changes of the owner are lost" "$out"
  grep -q "^// mine" "$dir/code/client/RecolteScreen.blood" && test ! -e "$dir/sounds/Musique.sound" || stop "changed: a file of the owner was written"
  grep -q "Price: 45" "$dir/code/shared/BoutiqueSettings.blood" || stop "changed: the new price is not there"
  sed -i '/^cadeau/d' "$dir/studio.fiche"
  "$studio" game "$dir" >"$out" || stop "changed: a part less" "$out"
  jq -e '.removed | contains(["play/Cadeau.play"])' "$out" >/dev/null && test ! -e "$dir/code/server/Quotidien.blood" || stop "changed: an old part stays" "$out"
  if grep -q quotidien "$dir/studio.kits"; then stop "changed: the old kit is still in the list"; fi
  "$studio" new "$tmp/Other" >/dev/null
  if "$studio" game "$fiches/SweetSpace.fiche" "$tmp/Other" >"$out"; then stop "another game was covered" "$out"; fi
  echo "ok   a game made again keeps what its owner changed"
}

# The plays count the money themselves: a wrong number in the game is seen.
seen() {
  local dir="$tmp/seen" out="$tmp/seen.json" what file change
  "$studio" game "$fiches/RoyaumeMine.fiche" "$dir" >"$out" || stop "seen: studio game" "$out"
  while IFS='|' read -r what file change; do
    cp "$dir/code/$file" "$tmp/kept"
    sed -i "$change" "$dir/code/$file"
    ! cmp -s "$tmp/kept" "$dir/code/$file" || stop "$what: the change did nothing"
    if "$studio" play "$dir" >"$out"; then stop "$what: no play saw it"; fi
    cp "$tmp/kept" "$dir/code/$file"
  done <<'CHANGES'
a wrong gain|shared/RecolteSettings.blood|s/Gain: 5,/Gain: 6,/
a wrong price|shared/BoutiqueSettings.blood|s/Price: 150/Price: 140/
a tool without effect|shared/RecolteSettings.blood|s/PiocheEnFer: 2, PiocheDOr: 4//
a zone open for nothing|shared/ZonesSettings.blood|s/Price: 500/Price: 0/
CHANGES
  "$studio" play "$dir" >"$out" || stop "seen: the game is not back" "$out"
  echo "ok   the plays see a wrong gain, a wrong price, a useless tool and a free zone"
}

# Very hard objects that come back after an hour.
slow() {
  local out="$tmp/slow.json"
  printf 'nom Slow\nmonnaie Or\nzone Pre\nobjet Roc gain 5 coups 1000 retour 3600\nobjet Pic gain 5 coups 1000 retour 3600\narticle Pelle prix 5 force 2\n' >"$tmp/Slow.fiche"
  "$studio" game "$tmp/Slow.fiche" "$tmp/slow game" >"$out" || stop "slow objects" "$out"
  grep -q "studio ux '$tmp/slow game'" "$out" || stop "a folder with a space needs quotes" "$out"
  echo "ok   slow objects, and a folder with a space"
}

jobs=()
for name in RoyaumeMine SweetSpace; do made "$name" "$fiches/$name.fiche" & jobs+=($!); done
made Largest "$tmp/Largest.fiche" & jobs+=($!)
answers & jobs+=($!)
changed & jobs+=($!)
seen & jobs+=($!)
slow & jobs+=($!)
bad=0
for job in "${jobs[@]}"; do wait "$job" || bad=1; done
[[ $bad -eq 0 ]] || exit 1
echo "studio game: ok"
