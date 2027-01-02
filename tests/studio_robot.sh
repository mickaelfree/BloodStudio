#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The false player: small games with one defect each, healthy games where
# everything moves, the example, and a new game with every kit. Nothing is online.
# With an argument, the reports go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
here="$root/tests/robot"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
[[ -x "$build/studio" && -x "$build/bloodstudio-luau" ]] || { echo "Run make game-tools first" >&2; exit 2; }
command -v jq >/dev/null || { echo "jq is missing" >&2; exit 2; }
bash "$root/tools/build-tools.sh" robot >/dev/null
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $*" >&2; exit 1; }
state() { (cd "$1" && find . -type f -not -path './build/*' -exec sha256sum {} + | sort); }

mkdir "$tmp/games" "$tmp/out" "$tmp/again"
for game in "$here"/jeux/*/; do
  name="$(basename "$game")"
  cp -r "$here/commun" "$tmp/games/$name"
  cp -r "$game." "$tmp/games/$name/"
done
cp -r "$root/games/CoinRush" "$tmp/games/CoinRush"
# A game has one genre: the others are tried alone, each in a new game.
genres=" course obby tycoon "
# Two samples stand away from the ground of a new game, and nobody walks there: « on n'y va pas
# à pied », says kits/actions/README.md, and the map of comportement says it too. What is on them
# is never seen, name by name: one thing more, or one less, and the proof fails. Each is also
# tried alone, on a map small enough for the robot to be sure.
away='{"actions": ["Actions/Cat1", "Actions/Fire1", "Actions/Fire10", "Actions/Fire11", "Actions/Fire12", "Actions/Fire2", "Actions/Fire3", "Actions/Fire4", "Actions/Fire5", "Actions/Fire6", "Actions/Fire7", "Actions/Fire8", "Actions/Fire9", "Actions/Horse1", "Actions/Pump"],
  "comportement": ["EnnemisVivants/Brute2", "EnnemisVivants/Brute3", "EnnemisVivants/Brute4", "EnnemisVivants/Brute5", "EnnemisVivants/Brute6"]}'
far=" actions comportement "
for game in kits $far $genres; do "$build/studio" new "$tmp/games/$game" >/dev/null; done
for kit in "$root"/kits/*/kit.txt; do
  kit="$(basename "$(dirname "$kit")")"
  game=kits
  [[ "$genres" != *" $kit "* ]] || game="$kit"
  "$build/studio" add "$tmp/games/$game" "$kit" >/dev/null || stop "studio add $kit"
  [[ "$far" != *" $kit "* ]] || "$build/studio" add "$tmp/games/$kit" "$kit" >/dev/null || stop "studio add $kit, alone"
done
for game in "$tmp"/games/*/; do state "$game"; done >"$tmp/before"

# Every game twice: the same game gives the same bytes.
export build tmp
one() {
  # The time of the processor: what else runs on the machine does not count.
  local TIMEFORMAT='%3U %3S'
  { time "$build/studio" robot "$tmp/games/$1" --json >"$tmp/$2/$1.json" 2>"$tmp/$2/$1.err"; } 2>"$tmp/$2/$1.time" || { echo "FAIL robot $1" >&2; cat "$tmp/$2/$1.json" "$tmp/$2/$1.err" >&2; return 1; }
  awk '{ printf "%d\n", ($1 + $2) * 1000 }' "$tmp/$2/$1.time" >"$tmp/$2/$1.ms"
}
export -f one
for name in $(ls "$tmp/games"); do echo "$name out"; echo "$name again"; done | xargs -P4 -L1 bash -c 'one "$0" "$1"' || stop "the robot stopped"
for name in $(ls "$tmp/games"); do cmp "$tmp/out/$name.json" "$tmp/again/$name.json" || stop "$name: two reports differ"; done
for game in "$tmp"/games/*/; do state "$game"; done | cmp - "$tmp/before" || stop "the robot changed a game"

shape='(.ok | type) == "boolean" and (.secondes | type) == "number" and (.actions | type) == "number" and (.vu | (.objets, .ecrans, .jamais) | type == "array")
  and all(.defauts[]; (.code, .quoi, .ou, .action | type == "string" and . != "") and (.niveau | IN("grave", "moyen", "léger", "à regarder")))
  and .ok == ([.defauts[] | select(.niveau == "grave")] == [])'
count=0
for report in "$tmp"/out/*.json; do
  name="$(basename "$report" .json)"
  jq -e "$shape" "$report" >/dev/null || { cat "$report" >&2; stop "$name: the JSON of studio note"; }
  [[ "$name" == kits ]] && continue
  if [[ "$genres" == *" $name "* ]]; then
    jq -e '.ok and ([.defauts[] | select(.niveau != "à regarder")] == []) and .vu.jamais == []' "$report" >/dev/null || { cat "$report" >&2; stop "a new game with the kit $name"; }
    continue
  fi
  if [[ "$far" == *" $name "* ]]; then
    jq -e --arg kit "$name" --argjson away "$away" '(.vu.jamais | sort) == ($away[$kit] | sort) and all(.defauts[]; .niveau == "à regarder" or (.code | IN("zone-jamais-atteinte", "partie-impossible")))' "$report" >/dev/null || { cat "$report" >&2; stop "a new game with the kit $name alone"; }
    continue
  fi
  # What is expected and not found, then what is found and not expected.
  while read -r game code level place; do
    [[ "$game" == "$name" ]] || continue
    jq -e --arg c "$code" --arg l "$level" --arg p "$place" 'any(.defauts[]; .code == $c and .niveau == $l and (.ou | test($p)))' "$report" >/dev/null || { cat "$report" >&2; stop "$name: not found: $code $place"; }
    count=$((count + 1))
  done <"$here/attendus.txt"
  want="$(grep -c "^$name " "$here/attendus.txt" || true)"
  jq -e --argjson n "$want" '.defauts | length == $n' "$report" >/dev/null || { cat "$report" >&2; stop "$name: a false alert"; }
done
[[ "$count" == "$(grep -vc '^#' "$here/attendus.txt")" ]] || stop "a line of attendus.txt has no game"

# A new game with every kit: nothing serious, everything seen but what is $away, and quickly.
# These are true, and wait for their kits and for the simulator. Each line may go once it is corrected:
# - TextBounds without a place on the screen (studio/sim/existing_gui.blood);
# - the kit tours writes over the menu button and the bag on a phone;
# - the banner of the kit tutoriel covers the title of the menu.
known='["erreur-script code/client/ReglagesTextes.blood:12 (ligne du Luau produit)", "bouton-masque Menu/Open", "texte-masque Sac/Gauge/Amount", "texte-masque Menu/Panel/Title"]'
jq -e --argjson known "$known" --argjson away "$away" '([.defauts[] | select(.niveau != "à regarder") | "\(.code) \(.ou)"] - $known == []) and (.vu.jamais | sort) == ($away | add | sort) and (.vu.ecrans | contains(["Boutique/Panel", "Pets/Panel", "Produits/Panel", "Zones/Panel"]))' \
  "$tmp/out/kits.json" >/dev/null || { cat "$tmp/out/kits.json" >&2; stop "a new game with every kit"; }
ms="$(cat "$tmp/out/kits.ms")"
# Of processor, over all the visits that play side by side: a minute on four cores.
((ms < 240000)) || stop "a game with every kit takes $ms ms"

# For a person, and for a folder that is not a game.
"$build/studio" robot "$tmp/games/achat" >"$tmp/text"
grep -q '^grave · achat-vide · Shop/Buy$' "$tmp/text" || { cat "$tmp/text" >&2; stop "the text report"; }
"$build/studio" robot "$tmp/nothing" --json >"$tmp/none" && stop "a missing game was accepted"
jq -e '.ok == false and (.error | length > 0)' "$tmp/none" >/dev/null || stop "the error of a missing game"

if [[ -n "${1:-}" ]]; then mkdir -p "$1"; cp "$tmp"/out/*.json "$1/"; fi
echo "$count defects found in $(cut -d' ' -f1 "$here/attendus.txt" | grep -v '^#' | sort -u | wc -l) games, no false alert in $(ls "$here/jeux" | while read -r g; do grep -q "^$g " "$here/attendus.txt" || echo "$g"; done | wc -l) healthy games and CoinRush"
echo "every kit: $(jq -r '"\(.actions) actions, \(.defauts | length) to look at"' "$tmp/out/kits.json"), $ms ms"
echo "studio robot test passed"
