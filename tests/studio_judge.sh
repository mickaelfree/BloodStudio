#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The note of a game: four games in the right order, each fault found on its own,
# commands that really help, corrections that never break. Nothing is online.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
here="$root/tests/judge"
export PATH="$HOME/.blood-studio/bin:$PATH" BLOOD_TOOLCHAIN="${BLOOD_TOOLCHAIN:-0.0.29}"
[[ -x "$root/build/studio" && -x "$root/build/bloodstudio-luau" && -x "$root/build/bloodstudio-ux" ]] || { echo "Run make game-tools first" >&2; exit 2; }
command -v jq >/dev/null || { echo "jq is missing" >&2; exit 2; }
bash "$root/tools/build-tools.sh" judge >/dev/null
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $*" >&2; exit 1; }

# The same programs without the robot, so that these notes depend on this tool
# alone, then with one that always says the same.
mkdir -p "$tmp/w/build" "$tmp/r/build"
for to in w r; do
  for file in "$root"/build/*; do
    [[ -f "$file" && -x "$file" && "$file" != */bloodstudio-robot ]] && cp "$file" "$tmp/$to/build/"
  done
  ln -s "$root/kits" "$tmp/$to/kits"
  ln -s "$root/styles-jeu" "$tmp/$to/styles-jeu"
done
cat >"$tmp/r/build/bloodstudio-robot" <<'ROBOT'
#!/bin/sh
[ "$1" = robot ] && [ "$3" = --json ] || exit 3
echo '{"ok":false,"secondes":2,"actions":40,"defauts":[{"code":"achat.vide","niveau":"grave","quoi":"payé sans rien recevoir","ou":"Boutique/Buy","action":"donner l objet"},{"code":"jamais","niveau":"à regarder","quoi":"Grotte jamais atteinte","ou":"Grotte","action":""}],"vu":{"objets":[],"ecrans":[],"jamais":[]}}'
ROBOT
chmod +x "$tmp/r/build/bloodstudio-robot"
cd "$tmp/w"
studio="$tmp/w/build/studio"
export studio
mkdir games out
cp -r "$here"/{vide,moyen,bon,sans-son} "$root/games/CoinRush" "$root/swarm/essais/MineRush" games/
rm -rf games/*/build
state() { (cd "$1" && find . -type f -not -path './build/*' -exec sha256sum {} + | LC_ALL=C sort); }
note() { "$studio" note "$1" --json >"$2" || { cat "$2" >&2; stop "note $1"; }; }

state games >before
jobs=()
wait_all() { for job in "${jobs[@]}"; do wait "$job" || exit 1; done; jobs=(); }
for game in vide moyen sans-son bon CoinRush MineRush; do note games/$game out/$game.json & jobs+=($!); done
wait_all
for game in vide moyen bon CoinRush MineRush; do note games/$game out/$game.again & jobs+=($!); done
(cd "$tmp/r" && ./build/studio note ../w/games/bon --json >"$tmp/robot.json") & jobs+=($!)
"$studio" next games/MineRush >out/MineRush.next & jobs+=($!)
wait_all
state games >after
cmp -s before after || stop "a note wrote in the game"
for game in vide moyen bon CoinRush MineRush; do cmp "out/$game.json" "out/$game.again" || stop "$game: two notes differ"; done
of() { jq .note "out/$1.json"; }
order="vide $(of vide) < moyen $(of moyen) < sans-son $(of sans-son) < bon $(of bon)"
(( $(of vide) < $(of moyen) && $(of moyen) < $(of sans-son) && $(of sans-son) < $(of bon) )) || stop "order: $order"
(( $(of vide) <= 20 && $(of bon) >= 90 )) || stop "scale: $order"
for file in out/*.json; do
  # The sum is the sum, and each lost point says why, where, and how to win it back.
  jq -e '.note == ([.sujets[].points] | add) and ([.sujets[].sur] | add) == 100 and 100 - .note == ([.pertes[].points] | add // 0)
    and all(.pertes[]; .quoi != "" and .ou != "" and .action != "" and .commande != "") and .robot == false
    and any(.regarder[]; .quoi | test("robot manque")) and any(.regarder[]; .quoi | test("vrais joueurs"))' "$file" >/dev/null || stop "$file is not a full note"
done
# What a person had written of this game in swarm/essais/README.md, found alone.
for code in beauté.carte sons.muet beauté.modèle boucle.but oubli.monnaie pouces.joystick; do
  jq -e --arg c "$code" 'any(.pertes[]; .code == $c and .points > 0)' out/MineRush.json >/dev/null || stop "MineRush: $code not found"
done
(( $(of MineRush) < $(of CoinRush) )) || stop "MineRush is not below CoinRush"
# The robot counts when it answers.
jq -e --argjson n "$(of bon)" '.robot and .note == $n - 6 and .pertes[0].code == "robot.achat.vide" and any(.regarder[]; .quoi | test("Grotte"))' "$tmp/robot.json" >/dev/null || { cat "$tmp/robot.json" >&2; stop "robot"; }

# One fault at a time, in the good game.
count=0
defect() { # NUMBER CODE COMMAND
  local dir="games/d$1"
  cp -r "$here/bon" "$dir"
  (cd "$dir" && eval "$3") >/dev/null || stop "defect $1: $3"
  note "$dir" "out/d$1.json"
  jq -e --arg c "$2" --argjson n "$(of bon)" '.note < $n and any(.pertes[]; .points > 0 and .commande != "" and (.code == $c or ($c == "ux" and .sujet == "UX")))' "out/d$1.json" >/dev/null || { cat "out/d$1.json" >&2; stop "not found: $2 ($3)"; }
}
while IFS= read -r line; do
  [[ -z "$line" || "$line" == \#* ]] && continue
  count=$((count + 1))
  defect "$count" "${line%% | *}" "${line#* | }" & jobs+=($!)
  (( ${#jobs[@]} < 4 )) || wait_all
done <"$here/defauts.txt"
wait_all

# Follow `next` to the letter: never the same command twice, never a lower note.
follow() { # GAME GOAL
  local last now step command seen=""
  cp -r "$here/$1" "games/suite-$1"
  last="$(jq .note "out/$1.json")"
  for step in $(seq 14); do
    "$studio" next "games/suite-$1" --json >"out/$1.next"
    command="$(jq -r '.suite.commande // ""' "out/$1.next")"
    now="$(jq .note "out/$1.next")"
    (( now >= last )) || stop "$1: the note went from $last to $now after: $seen"
    last="$now"
    # Only the files to send to Roblox are left: a person does it.
    [[ -n "$command" && "$command" != *" sons games/"* ]] || break
    [[ "$seen" != *"$command"* ]] || stop "$1: the same command twice: $command"
    seen+="$command"$'\n'
    # Here the real player's sentence is written, as asked.
    eval "${command//ECRIRE ICI LE BUT/$2}" >/dev/null || stop "$1: the command fails: $command"
  done
  echo "$1 $(jq .note "out/$1.json") → $last in $((step - 1)) commands" >"out/$1.way"
  (( last >= 90 )) || { cat "out/$1.next" >&2; stop "$1 stays at $last"; }
}
follow moyen "Touche les 3 pièces" & jobs+=($!)

# Corrections. Three screens that want the same place: the buttons stay apart.
"$studio" new games/kits >/dev/null
for kit in boutique pets quotidien; do "$studio" add games/kits $kit >/dev/null; done
cp "$root"/tests/ux/menus/ui/{Boutique,Pets,Quotidien}.ui games/kits/ui/
printf 'play Nowhere\n' >games/kits/videos/Trailer.video
correct() {
  state games/kits >kits.0
  note games/kits out/kits.json
  "$studio" fix games/kits >out/kits.fix
  grep -q "Rien n'est écrit" out/kits.fix || { cat out/kits.fix >&2; stop "fix proposes nothing"; }
  state games/kits | cmp -s kits.0 - || stop "fix wrote without --write"
  "$studio" fix games/kits --write --json >out/kits.done
  jq -e '.ecrit and .apres > .avant and (.fichiers | index("videos/Trailer.video") != null)' out/kits.done >/dev/null || { cat out/kits.done >&2; stop "fix --write"; }
  note games/kits out/kits.after
  jq -e --argjson n "$(jq .apres out/kits.done)" '.note == $n and ([.pertes[] | select(.code == "doigt.dessus" or .code == "boucle.échec" or .code == "oubli.partie")] == [])' out/kits.after >/dev/null || { cat out/kits.after >&2; stop "the written game is not the one that was tried"; }
  "$studio" play games/kits >/dev/null || stop "a play stopped passing"
}
correct & jobs+=($!)
wait_all
# A larger text would leave its box: the correction is tried, then taken back.
cp -r "$here/bon" games/serre
sed -i 's/Size 0 340 0 40/Size 0 150 0 24/; s/TextSize 20/TextSize 14/' games/serre/ui/Hud.ui
state games/serre >serre.0
"$studio" fix games/serre --write --json >out/serre.json & jobs+=($!)
"$studio" build games/bon >/dev/null
"$studio" import games/bon/build/Bon.rbxl games/ancien >/dev/null
note games/ancien out/ancien.json & jobs+=($!)
"$studio" new games/zones >/dev/null
"$studio" add games/zones zones >/dev/null
note games/zones out/zones.json & jobs+=($!)
wait_all
jq -e '(.annule | length) == 1 and .ecrit == false and .fichiers == [] and .avant == .apres' out/serre.json >/dev/null || { cat out/serre.json >&2; stop "a harmful correction was kept"; }
state games/serre | cmp -s serre.0 - || stop "a correction taken back left something"
jq -e '.construit and .note > 70 and ([.pertes[].code] | index("boucle.but") == null and index("sons.aucun") == null)' out/ancien.json >/dev/null || { cat out/ancien.json >&2; stop "an existing game"; }

jq -e '[.pertes[].code] | index("boucle.but") == null' out/zones.json >/dev/null || stop "the goal of the kit zones was not seen"

# The cost: read, or said to be missing. Never a number from nowhere.
env -u STUDIO_SESSION "$studio" cost games/CoinRush --json | jq -e '.connu == false and .tokens == null and .appels == null' >/dev/null || stop "cost without a journal"
"$studio" cost games/CoinRush --session "$here/journal.jsonl" --json | jq -e '.connu and .appels == 3 and .reponses == 2 and .tokens == {"entree":110,"cache_ecrit":2000,"cache_lu":2100,"sortie":120,"total":4330}' >/dev/null || stop "cost of a journal"
printf 'hello\n' >empty.jsonl
"$studio" cost games/CoinRush --session empty.jsonl --json | jq -e '.connu == false' >/dev/null || stop "cost of an empty journal"
"$studio" cost games/CoinRush --session nowhere.jsonl >/dev/null && stop "a missing journal"
"$studio" note nowhere >out/none && stop "a missing game"
jq -e '.ok == false' out/none >/dev/null || stop "the reason for a missing game"

echo "$order; CoinRush $(of CoinRush), MineRush $(of MineRush)"
echo "$count faults found one by one; next: $(cat out/moyen.way); fix: kits $(jq -r '"\(.avant) → \(.apres)"' out/kits.done)"
echo "robot: a false one was read here; the real one is $([[ -x "$root/build/bloodstudio-robot" ]] && "$root/build/studio" robot "$root/games/CoinRush" --json 2>/dev/null | jq -e .defauts >/dev/null 2>&1 && echo present || echo "missing, so not tested")"
echo "studio judge test passed"
