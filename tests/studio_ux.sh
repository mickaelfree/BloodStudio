#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The check of the screens of a game: a game with every fault on purpose, one
# without any, then the kits and the example. Nothing is online.
# With an argument, the reports and their pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
here="$root/tests/ux"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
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
# The kits as they are, then the same games with older screens full of faults:
# a better kit must not take the proofs away.
cp -r "$tmp/kits" "$tmp/fresh"
cp "$here/menus/ui/"*.ui "$tmp/kits/ui/"
mkdir "$tmp/out"
jobs=()
for game in bad clean kits fresh; do ux "$tmp/$game" "$tmp/out/$game" & jobs+=($!); done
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
# What a gamepad meets is proven by studio/ux/pad.blood and ways_tests.blood.
cut -d' ' -f1 "$here/bad.codes" | sort -u | comm -13 - <(grep -v "^tous\.\(sortie\|premier\|parcours\)$" "$tmp/found") >"$tmp/more"
[[ ! -s "$tmp/more" ]] || stop "codes without a proof: $(tr '\n' ' ' <"$tmp/more")"
jq -e '[.defauts[] | select(.code != "tous.sortie" and .code != "tous.premier")] == [] and .erreurs == [] and .complet' "$tmp/out/clean/rapport.json" >/dev/null || { cat "$tmp/out/clean.txt" >&2; stop "false alert"; }
jq -e '[.ecrans[] | select(.sorties != [])] | length == 1' "$tmp/out/clean/rapport.json" >/dev/null || stop "the menu of the clean game was not opened"
# Every menu of the kits is opened and closed.
jq -e '.complet and ([.ecrans[1:][] | select(.sorties != [])] | length) >= 4' "$tmp/out/kits/rapport.json" >/dev/null || stop "menus of the kits"
jq -e '.complet and ([.ecrans[1:][] | select(.sorties != [])] | length) >= 4 and ([.defauts[] | select(.niveau == "grave")] == [])' "$tmp/out/fresh/rapport.json" >/dev/null || { cat "$tmp/out/fresh.txt" >&2; stop "a kit has a serious fault"; }
# Same game, same bytes.
diff -r "$tmp/out/bad" "$tmp/again" >/dev/null || stop "two reports differ"

# The corrections, in a new game, in an existing one and for a group of buttons
# that stands in a box without color. Nothing is written without --write.
"$build/studio" build "$tmp/kits" >/dev/null
"$build/studio" import "$tmp/kits/build/kits.rbxl" "$tmp/old" >/dev/null
cp -r "$tmp/old" "$tmp/notch"
printf 'set StarterGui/Pets ScreenInsets:Enum 0\n' >"$tmp/notch/changes/notch.edit"
"$build/studio" new "$tmp/group" >/dev/null
rm "$tmp/group"/ui/*
cp -r "$here/group/." "$tmp/group/"
fixed() { # GAME SCREEN FILE
  local dir="$tmp/$1" out="$tmp/$1.fix" before after
  before="$(cd "$dir" && find . -type f -not -path './build/*' -exec sha256sum {} + | sort)"
  "$build/bloodstudio-ux" "$dir" --fix "$2" >"$out"
  after="$(cd "$dir" && find . -type f -not -path './build/*' -exec sha256sum {} + | sort)"
  [[ "$before" == "$after" ]] || stop "$1: --fix wrote without --write"
  "$build/bloodstudio-ux" "$dir" --fix "$2" --write >"$out"
  grep -q "^Écrit dans $3" "$out" || { cat "$out" >&2; stop "$1: nothing written"; }
  # Size, place and color only: never a text or an element.
  if sed -n '/^Corrigés/q; /^ *[0-9]* [+-]/p' "$out" | grep -vE '^ *[0-9]+ [+-] (set "[^"]*" )?(Size|Position|TextSize|TextColor3|BackgroundColor3) [-0-9. ]+$' >&2; then stop "$1: another value changed"; fi
  "$build/studio" check "$dir" >/dev/null || stop "$1: the corrected game is broken"
  "$build/bloodstudio-ux" "$dir" --json >"$dir.json"
  "$build/bloodstudio-ux" "$dir" --fix "$2" | grep -q "^Rien à écrire" || stop "$1: the second correction is not empty"
}
none() { # GAME CODE ELEMENT
  jq -e --arg c "$2" --arg i "$3" '[.defauts[] | select(.code == $c) | .elements[] | select(startswith($i))] == []' "$tmp/$1.json" >/dev/null || stop "$1: $2 is still on $3"
}
# Without its margins, the screen goes under the notch and over the shop button.
"$build/bloodstudio-ux" "$tmp/notch" --json >"$tmp/notch.json"
jq -e 'any(.defauts[]; .code == "pouces.encoche" and .elements == ["Pets/Open"]) and any(.defauts[]; .code == "doigt.dessus" and .elements == ["Boutique/Open", "Pets/Open"])' "$tmp/notch.json" >/dev/null || stop "an existing game without margins"
jobs=()
fixed kits Boutique ui/Boutique.ui & jobs+=($!)
fixed old Boutique changes/ux-Boutique.edit & jobs+=($!)
fixed group Side ui/Side.ui & jobs+=($!)
for job in "${jobs[@]}"; do wait "$job"; done
for game in kits old; do for code in doigt.taille pouces.joystick lecture.contraste; do none $game $code Boutique/; done; done
for code in pouces.saut lecture.contraste lecture.taille; do none group $code Side/; done
"$build/bloodstudio-ux" "$tmp/bad" --fix Hud 2>"$tmp/said" && stop "a screen made by a script was changed"
grep -q "fait par un script" "$tmp/said" || stop "the reason of the refusal"

if [[ -n "${1:-}" ]]; then mkdir -p "$1"; cp -r "$tmp/out/." "$1/"; fi
echo "$count faults found, no false alert; kits: $(head -1 "$tmp/out/kits.txt")"
echo "corrections: $(head -1 "$tmp/kits.fix"); existing game: $(head -1 "$tmp/old.fix"); group: $(head -1 "$tmp/group.fix")"
echo "studio ux test passed"
