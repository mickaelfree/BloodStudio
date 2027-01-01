#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The screens with a style: same bytes twice, the same thing read back by Lune
# in the XML and binary files, added to new and existing games, played by their
# real scripts on six screens, with long words, big numbers and sudden closings.
# With an argument, the pictures of each screen go to this folder.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$root/build/tools:$HOME/.blood-studio/bin:$PATH"
studio="$root/build/studio"
styles="$root/build/styles"
here="$root/styles-jeu"
every="$(cd "$here" && ls -d */style.txt | cut -d/ -f1)"
test -x "$studio" -a -x "$root/build/bloodstudio-luau" || { echo "build/studio is missing: run make game-tools" >&2; exit 1; }
bash "$root/studio/styles/build.sh" >/dev/null
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
stop() { echo "FAIL $1" >&2; test ! -f "${2:-}" || cut -c1-2500 "$2" >&2; exit 1; }
refused() { local want="$1" code=0; shift; "$styles" "$@" >"$tmp/said" 2>&1 || code=$?; [[ $code -eq 2 ]] && grep -q -- "$want" "$tmp/said" || stop "expected a refusal: $want" "$tmp/said"; }
sum() { (cd "$1" && find . -path ./build -prune -o -type f -print0 | sort -z | xargs -0 sha256sum); }

# What Lune finds in a file, in the words of `--file list`.
cat >"$tmp/list.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local function n(v)
	local r = math.round(v * 10000) / 10000
	return tostring(r == 0 and 0 or r)
end
local function hex(c)
	return string.format("#%02x%02x%02x", math.round(c.R * 255), math.round(c.G * 255), math.round(c.B * 255))
end
local function show(v)
	local kind = typeof(v)
	if kind == "string" then return (string.gsub(string.gsub(string.gsub(v, "\\", "\\\\"), "\n", "\\n"), "\t", "\\t"))
	elseif kind == "number" then return n(v)
	elseif kind == "boolean" then return tostring(v)
	elseif kind == "EnumItem" then return tostring(v.Value)
	elseif kind == "UDim" then return n(v.Scale) .. " " .. v.Offset
	elseif kind == "UDim2" then return n(v.X.Scale) .. " " .. v.X.Offset .. " " .. n(v.Y.Scale) .. " " .. v.Y.Offset
	elseif kind == "Vector2" then return n(v.X) .. " " .. n(v.Y)
	elseif kind == "Vector3" then return n(v.X) .. " " .. n(v.Y) .. " " .. n(v.Z)
	elseif kind == "Color3" then return hex(v)
	elseif kind == "Rect" then return n(v.Min.X) .. " " .. n(v.Min.Y) .. " " .. n(v.Max.X) .. " " .. n(v.Max.Y)
	elseif kind == "ColorSequence" or kind == "NumberSequence" then
		local out = {}
		for _, k in v.Keypoints do table.insert(out, n(k.Time) .. " " .. (kind == "ColorSequence" and hex(k.Value) or n(k.Value))) end
		return table.concat(out, " ")
	end
	return kind .. " " .. tostring(v)
end
local data = fs.readFile(process.args[1])
local roots
if string.sub(process.args[1], -6) == ".rbxlx" then
	roots = roblox.deserializePlace(data):GetService("StarterGui"):GetChildren()
else
	roots = roblox.deserializeModel(data)
end
-- The names to look for come from our list: a property missing in the file fails.
local out, at, spot, fonts = {}, nil, {}, {}
for number, weight, italic, family in string.gmatch(fs.readFile(process.args[4]), "(%d+)\t(%d+) (%d+) rbxasset://fonts/families/([^\n]-)%.json") do
	if italic == "0" then fonts[family .. " " .. weight] = tonumber(number) end
end
local function walk(item, above)
	local path = above == "" and item.Name or above .. "/" .. item.Name
	table.insert(spot, { item, path })
	for _, child in item:GetChildren() do walk(child, path) end
end
for _, item in roots do walk(item, "") end
local index = 0
for line in string.gmatch(fs.readFile(process.args[2]), "([^\n]*)\n") do
	local name, rest = string.match(line, "^  (%S+) ?(.*)$")
	if not name then
		index += 1
		at = spot[index]
		table.insert(out, at and at[2] .. " " .. at[1].ClassName or "nothing")
	else
		local ok, v = pcall(function() return at[1][name] end)
		-- Lune gives the newer name of two properties, with the same meaning.
		if not ok or v == nil then
			if name == "Font" then ok, v = pcall(function() return fonts[string.match(at[1].FontFace.Family, "([^/]+)%.json$") .. " " .. at[1].FontFace.Weight.Value] end)
			elseif name == "IgnoreGuiInset" then ok, v = pcall(function() return at[1].ScreenInsets.Value == 1 end) end
		end
		local words = ok and show(v) or "missing"
		table.insert(out, "  " .. name .. " " .. words)
	end
end
if index ~= #spot then table.insert(out, "instances: " .. #spot) end
fs.writeFile(process.args[3], table.concat(out, "\n") .. "\n")
LUAU

tripped() { # NAME FILE.ui
  local d="$tmp/trip-$1" kind; mkdir "$d"
  for kind in list rbxmx rbxlx rbxm; do
    "$styles" --file $kind "$2" "$d/$kind"; "$styles" --file $kind "$2" "$d/$kind.2"
    cmp "$d/$kind" "$d/$kind.2" || stop "$1: two $kind files differ"
  done
  for kind in rbxmx rbxlx rbxm; do
    cp "$d/$kind" "$d/f.$kind"
    lune run "$tmp/list.luau" "$d/f.$kind" "$d/list" "$d/read.$kind" "$root/studio/rbxl/defaults.blood"
    diff "$d/list" "$d/read.$kind" >"$d/diff" || stop "$1: $kind does not say the same thing" "$d/diff"
  done
  echo "ok   round trip $1: $(grep -c '^[^ ]' "$d/list") instances, $(grep -c '^ ' "$d/list") properties"
}

# One screen, in a new game and beside the kits, then filmed.
screen() { # STYLE WORD NAME
  local d="$tmp/$1_$2" out="$tmp/$1_$2.out" one="$1 $2"
  "$styles" --screen "$1" "$2" >"$d.ui"; "$styles" --screen "$1" "$2" | cmp - "$d.ui" || stop "$one: two screens differ"
  tripped "$1-$2" "$d.ui"
  "$studio" new "$d" >"$out" || stop "$one: new game" "$out"; rm "$d"/play/*
  "$styles" "$d" "$1" "$2" >"$out" || stop "$one: not added" "$out"
  sum "$d" >"$d.sum"
  "$styles" "$d" "$1" "$2" | grep -q '"files":\[\]' || stop "$one was added twice"
  sum "$d" | cmp - "$d.sum" || stop "$one: adding twice changed the game"
  # A screen that only a script of the game can open has a helper for its play.
  local helper="$here/essais/code/$3.blood"
  if test -f "$here/play/$3.play"; then cp "$here/play/$3.play" "$d/play/"; helper=""; else cp "$here/essais/$3.play" "$d/play/"; cp "$helper" "$d/code/server/Essai$3.blood"; fi
  "$studio" build "$d" >"$out" || stop "$one: build" "$out"; "$studio" build "$d" | cmp - "$out" || stop "$one: two builds differ"
  lune run "$root/tests/studio_place.luau" "$d/build/$(basename "$d").rbxl" >/dev/null || stop "$one: the place does not open"
  "$studio" play "$d" >"$out" || stop "$one: play" "$out"; "$studio" play "$d" | cmp - "$out" || stop "$one: two plays differ"
  test -z "$helper" || rm "$d/code/server/Essai$3.blood"
  echo "ok   play $1 $2: $(grep -o '"passed":\[[^]]*\]' "$out" | grep -o '","\|\["' | wc -l) checks"
  local jobs=() story
  for story in "$here/play/$3.film" "$here"/essais/"$3"-*.film; do
    ( test -f "$story" || exit 0
      name="$(basename "$story" .film)"
      "$styles" "$d" --film "$story" "$d/film-$name" >"$d/$name.json" || stop "$one: film $name" "$d/$name.json"
      grep -q '"problems":\[\]' "$d/$name.json" || stop "$one: $name" "$d/$name.json"
      echo "ok   film $1 $name: $(ls "$d/film-$name" | wc -l) pictures" ) & jobs+=($!)
  done
  for story in "${jobs[@]}"; do wait "$story" || exit 1; done
  # Closing in the middle of anything gives back the game as it was.
  local cut="$d/film-$3-coupures" p
  if test -d "$cut"; then
    test -f "$cut/calme-ferme.png" || stop "$one: no sudden closing"
    for p in "$cut"/apres-*.png "$cut/calme-ferme.png"; do cmp "$cut/avant.png" "$p" || stop "$one: something stays after $(basename "$p")"; done
    cmp "$cut/ouvert.png" "$cut/rouvert.png" || stop "$one: it does not open the same again"
  fi
  # Another way to ask gives the same picture.
  "$styles" "$d" --film "$2" "$d/again" >/dev/null; diff -r "$d/again" "$d/film-$3" || stop "$one: two films differ"
  if test -n "${shots:-}"; then mkdir -p "$shots/$1/$2"; cp "$d/film-$3"/*.png "$d"/film-"$3"-*/*.png "$shots/$1/$2/"; fi
}
shots="${1:-}"
if ! command -v lune >/dev/null; then echo "lune is missing: run make tools" >&2; exit 1; fi

"$styles" "$tmp" >"$tmp/all"
list=(); while read -r style word name; do list+=("$style $word $name"); done < <(for f in "$here"/*/style.txt; do s="$(basename "$(dirname "$f")")"; awk -v s="$s" '$1 == "screen" { print s, $2, $3 }' "$f"; done)
for row in "${list[@]}"; do read -r style word name <<<"$row"; grep -q "\"name\":\"$word\"" "$tmp/all" || stop "the list forgets $word"; done
# Beside the kits, the money and the heroes are kept; and a name is never taken.
beside() {
local g="$tmp/Kits"; "$studio" new "$g" >/dev/null; rm "$g"/play/*
"$studio" add "$g" monnaie >/dev/null; rm -f "$g"/play/*
"$styles" "$g" arene invocation >/dev/null
sed -i 's/Start: 50,/Start: 1050,/' "$g/code/shared/MonnaieSettings.blood"
cat >"$g/play/Garde.play" <<'PLAY'
join Ana
wait 4
click Ana Invocation.Ouvrir
click Ana Invocation.Scene.Dix
wait 3
expect-text Ana Invocation.Scene.Gemmes.Nombre 150
click Ana Invocation.Revelation.Ecran
click Ana Invocation.Scene.Dix
wait 1
expect-text Ana Invocation.Scene.Message Pas assez de gemmes
expect-stat Ana Cash 150
leave Ana
wait 5
join Ana
wait 4
expect-stat Ana Cash 150
click Ana Invocation.Ouvrir
click Ana Invocation.Scene.Un
wait 2
expect-text Ana Invocation.Scene.Gemmes.Nombre 50
PLAY
"$studio" play "$g" >"$tmp/beside.out" || stop "beside the kits" "$tmp/beside.out"
echo "ok   beside the kits"
}

# A client that lies: nothing is taken and nothing is given. Then 600 honest
# draws keep the two promises of the screen.
liar() {
local g="$tmp/Cheat"; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
"$styles" "$g" arene invocation >/dev/null
sed -i 's/Depart: 5000,/Depart: 1000000,/' "$g/code/shared/InvocationReglages.blood"
cat >"$g/code/client/Liar.blood" <<'BLOOD'
//! luau
namespace liar

pub fn main() {
    let player = game.GetService("Players").LocalPlayer
    let Storage = game.GetService("ReplicatedStorage")
    let Settings = require(Storage.WaitForChild("InvocationReglages"))
    let ask = Storage.WaitForChild("InvocationTirer")
    task.wait(2)
    let bad = 0
    for (_, wanted) in [0, -1, 2, 9.5, 11, 1000000000, "1", "10", true, Table {}, 0 / 0] {
        if ask.InvokeServer(wanted).Etat == "Bien" { bad += 1 }
        task.wait(0.6)
    }
    if ask.InvokeServer().Etat == "Bien" { bad += 1 }
    print("lies accepted ${bad} money ${player.GetAttribute("Money")}")
    task.wait(1)
    let won = 0
    for _ in 1..=20 { task.spawn({ => if ask.InvokeServer(1).Etat == "Bien" { won += 1 } }) }
    task.wait(1)
    print("at once ${won} money ${player.GetAttribute("Money")}")
    let place = Table {}
    for (at, rank) in Settings.Raretes { place[rank.Id] = at }
    let (gap, worst, poor, count) = (1, 1, 0, Table {})
    for _ in 1..=60 {
        let answer = ask.InvokeServer(10)
        let best = 0
        for (_, gain) in answer.Gains {
            best = math.max(best, place[gain.Rang])
            count[gain.Rang] = (count[gain.Rang] || 0) + 1
            gap = if place[gain.Rang] >= place.Legendaire { 0 } else { gap + 1 }
            worst = math.max(worst, gap)
        }
        if best < place.Epique || luau.len(answer.Gains) != 10 { poor += 1 }
        task.wait(0.6)
    }
    print("lots without an epic ${poor}, guarantee kept ${worst < 50}, more rare than epic ${count.Rare > count.Epique}, more epic than legendary ${count.Epique > count.Legendaire}")
}
BLOOD
cat >"$g/play/Liar.play" <<'PLAY'
join Ana
wait 60
expect-log lies accepted 0 money 1000000
expect-log at once 1 money 999900
expect-log lots without an epic 0, guarantee kept true, more rare than epic true, more epic than legendary true
PLAY
"$studio" play "$g" >"$tmp/liar.out" || stop "a client that lies" "$tmp/liar.out"
echo "ok   a client that lies, and 600 draws"
}

# The same for the shop, with the kits: what is bought once is bought once, and
# it is still there when the player comes back. Two screens live in one game.
shop() {
local g="$tmp/Shop"; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
"$studio" add "$g" monnaie >/dev/null; rm -f "$g"/play/*
"$styles" "$g" bonbon boutique >/dev/null; "$styles" "$g" bonbon invocation >/dev/null
sed -i 's/Start: 50,/Start: 1050,/' "$g/code/shared/MonnaieSettings.blood"
cat >"$g/code/client/Liar.blood" <<'BLOOD'
//! luau
namespace liar

pub fn main() {
    let player = game.GetService("Players").LocalPlayer
    let ask = game.GetService("ReplicatedStorage").WaitForChild("MagasinAcheter")
    task.wait(2)
    let bad = 0
    for (_, wanted) in ["", "Rien", 1, true, Table {}, Table { Id: "Bottes", Prix: 0 }, "bottes"] {
        if ask.InvokeServer(wanted) == "Bien" { bad += 1 }
        task.wait(0.4)
    }
    if ask.InvokeServer() == "Bien" { bad += 1 }
    task.wait(0.4)
    let won = 0
    for _ in 1..=20 { task.spawn({ => if ask.InvokeServer("Bottes") == "Bien" { won += 1 } }) }
    task.wait(1)
    print("shop lies ${bad} at once ${won} again ${ask.InvokeServer("Bottes")} count ${player.GetAttribute("Objet_Bottes")}")
}
BLOOD
cat >"$g/play/Liar.play" <<'PLAY'
join Ana
wait 10
expect-log shop lies 0 at once 1 again Deja count 1
expect-stat Ana Cash 800
leave Ana
wait 5
join Ana
wait 4
click Ana Magasin.Ouvrir
wait 1
expect-text Ana Magasin.Scene.Choix.Possede Rare · À toi
expect-text Ana Magasin.Scene.Gemmes.Nombre 800
wait 6
expect-log shop lies 0 at once 0 again Deja count 1
click Ana Magasin.Scene.Fermer
wait 1
click Ana Invocation.Ouvrir
click Ana Invocation.Scene.Un
wait 2
expect-stat Ana Cash 700
PLAY
"$studio" play "$g" >"$tmp/shop.out" || stop "the shop and a client that lies" "$tmp/shop.out"
echo "ok   the shop beside the kits, and a client that lies"
}

# Two players trade. The two sums are the same before and after, whatever they
# send, whatever they change, and whoever leaves, at any moment.
trade() {
local g="$tmp/Trade" part; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
for part in monnaie pets; do "$studio" add "$g" $part >/dev/null; done; rm -f "$g"/play/*
for part in boutique pets echange; do "$styles" "$g" pirate $part >/dev/null || stop "trade: $part is not added"; done
sed -i 's/Start: 50,/Start: 2000,/; s/EveryAmount: 10,/EveryAmount: 0,/' "$g/code/shared/MonnaieSettings.blood"
# Sums of both players, in what is kept, each time somebody says /sum.
cat >"$g/code/server/Sums.blood" <<'BLOOD'
//! luau
namespace sums

pub fn main() {
    let Players = game.GetService("Players")
    let Donnees = require(script.Parent.EcranDonnees)
    let times = 0
    fn gift(player, boots, potions) {
        let mine = Donnees.lit(player, "Magasin").Objets
        mine.Bottes = boots
        mine.PotionRose = potions
        player.SetAttribute("Objet_Bottes", boots)
        player.SetAttribute("Objet_PotionRose", potions)
        player.SetAttribute("Porte_Objets", if boots > 0 { "Bottes" } else { "" })
    }
    fn count(player) {
        let boots = Donnees.lit(player, "Magasin").Objets.Bottes || 0
        let potions = Donnees.lit(player, "Magasin").Objets.PotionRose || 0
        return "${player.Name} ${Donnees.argent(player)} ${boots} ${potions} ${luau.len(Donnees.lit(player, "Pets").List)} ${player.GetAttribute("Porte_Objets") || ""}"
    }
    game.GetService("ServerStorage").WaitForChild("EchangeFait").Event.Connect({ player, gave, got => print("traded ${player.Name} gave ${luau.len(gave)} got ${luau.len(got)}") })
    Players.PlayerAdded.Connect({ player =>
        player.Chatted.Connect({ words =>
            if words == "/spend" { Donnees.prend(player, 1000) }
            if words == "/gift" {
                gift(Players.Ana, 1, 0)
                gift(Players.Bob, 0, 2)
                (require(script.Parent.Pets).give)(Players.Bob, "Fox")
                Donnees.prend(Players.Ana, 250)
                Donnees.prend(Players.Bob, 150)
            }
            if words != "/sum" { return }
            times += 1
            let all = Table {}
            for (_, one) in Players.GetPlayers() { table.insert(all, count(one)) }
            table.sort(all)
            print("sum ${times}: ${table.concat(all, ", ")}")
        })
    })
}
BLOOD
cat >"$g/play/Leaves.play" <<'PLAY'
join Ana
join Bob
wait 4
say Ana /gift
wait 1
say Ana /sum
wait 1
expect-log sum 1: Ana 1750 1 0 0 Bottes, Bob 1850 0 2 1
# 1. Bob leaves when everything is confirmed but his last yes.
click Ana Echange.Ouvrir
click Ana Echange.Scene.Joueurs.Lignes.Bob
wait 1
click Bob Echange.Invite.Oui
wait 1
click Ana Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case1
wait 4
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 2
click Ana Echange.Scene.Valider
wait 1
leave Bob
wait 1
expect-text Ana Echange.Scene.Message L'autre joueur est parti. Rien n'a bougé.
wait 5
join Bob
wait 5
say Ana /sum
wait 1
expect-log sum 2: Ana 1750 1 0 0 Bottes, Bob 1850 0 2 1
PLAY
cat >"$g/play/Spends.play" <<'PLAY'
join Ana
join Bob
wait 4
say Ana /gift
click Ana Echange.Ouvrir
# 2. Ana spends what she offered: the offer is made true again, nothing moves.
click Ana Echange.Scene.Joueurs.Lignes.Bob
wait 1
click Bob Echange.Invite.Oui
wait 1
repeat 17 click Ana Echange.Scene.Sac.Lignes.Case1
wait 1
expect-text Bob Echange.Scene.Sien.Places.Case1.Dessus.Nombre 1 700
wait 3
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 2
say Ana /spend
wait 1
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 1
expect-text Ana Echange.Scene.Message Il manque quelque chose : l'offre a été corrigée
expect-text Ana Echange.Scene.Mien.Places.Case1.Dessus.Nombre 750
say Ana /sum
wait 1
expect-log sum 1: Ana 750 1 0 0 Bottes, Bob 1850 0 2 1
click Ana Echange.Scene.Fermer
wait 1
expect-text Bob Echange.Scene.Message Échange annulé. Rien n'a bougé.
PLAY
cat >"$g/play/Together.play" <<'PLAY'
join Ana
join Bob
wait 4
say Ana /gift
# 3. Boots and 100 against a pet and a potion; both leave in the same second.
click Ana Echange.Ouvrir
click Ana Echange.Scene.Joueurs.Lignes.Bob
wait 1
click Bob Echange.Invite.Oui
wait 1
click Ana Echange.Scene.Sac.Lignes.Case1
click Ana Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case3
wait 4
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 2
click Bob Echange.Scene.Valider
click Ana Echange.Scene.Valider
leave Ana
leave Bob
wait 1
expect-log traded Ana gave 2 got 2
wait 6
join Ana
join Bob
wait 6
say Ana /sum
wait 1
expect-log sum 1: Ana 1650 0 1 1 , Bob 1950 1 1 0
click Ana Compagnons.Ouvrir
wait 1
expect-text Ana Compagnons.Scene.Places Dehors 0 / 3 · Sac 1 / 50
PLAY
cat >"$g/play/Outage.play" <<'PLAY'
# The store fails while the two entries are written: nothing was traded.
join Ana
join Bob
wait 4
say Ana /gift
click Ana Echange.Ouvrir
click Ana Echange.Scene.Joueurs.Lignes.Bob
wait 1
click Bob Echange.Invite.Oui
wait 1
click Ana Echange.Scene.Sac.Lignes.Case1
click Ana Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case3
wait 4
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 2
datastore fail 10
click Bob Echange.Scene.Valider
click Ana Echange.Scene.Valider
wait 1
# Both have given, neither has received; nothing stops it now.
click Ana Echange.Scene.Fermer
say Ana /sum
wait 1
expect-log sum 1: Ana 1650 0 0 0 , Bob 1850 0 1 0
wait 40
say Ana /sum
wait 1
expect-log sum 2: Ana 1750 1 0 0 , Bob 1850 0 2 1
PLAY
cat >"$g/play/Slow.play" <<'PLAY'
# Slow writes, and both leave before the word that decides: all or nothing.
join Ana
join Bob
wait 4
say Ana /gift
click Ana Echange.Ouvrir
click Ana Echange.Scene.Joueurs.Lignes.Bob
wait 1
click Bob Echange.Invite.Oui
wait 1
click Ana Echange.Scene.Sac.Lignes.Case1
click Ana Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case3
wait 4
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 2
datastore slow 2
click Bob Echange.Scene.Valider
click Ana Echange.Scene.Valider
leave Ana
leave Bob
wait 20
datastore slow 0
join Ana
join Bob
wait 12
say Ana /sum
wait 1
expect-log sum 1: Ana 1650 0 1 1 , Bob 1950 1 1 0
PLAY
cat >"$g/play/Doubt.play" <<'PLAY'
# Written, but the word that decides cannot be: it is asked again until it is known.
join Ana
join Bob
wait 4
say Ana /gift
click Ana Echange.Ouvrir
click Ana Echange.Scene.Joueurs.Lignes.Bob
wait 1
click Bob Echange.Invite.Oui
wait 1
click Ana Echange.Scene.Sac.Lignes.Case1
click Ana Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case2
click Bob Echange.Scene.Sac.Lignes.Case3
wait 4
click Ana Echange.Scene.Valider
click Bob Echange.Scene.Valider
wait 2
datastore slow 1
click Bob Echange.Scene.Valider
click Ana Echange.Scene.Valider
wait 0.3
datastore fail 6
wait 2
leave Ana
wait 60
datastore slow 0
join Ana
wait 12
say Ana /sum
wait 1
expect-log sum 1: Ana 1650 0 1 1 , Bob 1950 1 1 0
PLAY
"$studio" play "$g" >"$tmp/trade.out" || stop "a trade" "$tmp/trade.out"
echo "ok   trades: who leaves, who spends, who comes back"
}

# Clients that lie to the pets, the quests, the home and the end of a game,
# without any kit, then two that lie at the table of a trade.
liars() {
local g="$tmp/Liars" part; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
for part in pets quetes accueil fin; do "$styles" "$g" arene $part >/dev/null || stop "liars: $part is not added"; done
cat >"$g/code/server/Seen.blood" <<'BLOOD'
//! luau
namespace seen

pub fn main() {
    let Storage = game.GetService("ServerStorage")
    for (_, name) in ["AccueilJoue", "FinRejouer", "QuetePrise"] {
        let count = 0
        Storage.WaitForChild(name).Event.Connect({ =>
            count += 1
            print("${name} ${count}")
        })
    }
    game.GetService("Players").PlayerAdded.Connect({ player =>
        task.wait(14)
        // Words that are wrong, then the quest of ten eggs.
        for (_, pair) in [["Monstres", 1], ["Oeufs", -5], ["Oeufs", 0.5], [3, 3], ["Oeufs", 0 / 0]] { Storage.QueteAvance.Fire(player, pair[1], pair[2]) }
        Storage.FinMontrer.Fire(player, Table { Victoire: true, Gains: [Table { Nom: "Gemmes", Nombre: 25, Argent: true }, Table { Nom: "Épée", Nombre: 1 }] })
    })
}
BLOOD
cat >"$g/code/client/Liar.blood" <<'BLOOD'
//! luau
namespace liar

pub fn main() {
    let player = game.GetService("Players").LocalPlayer
    let Storage = game.GetService("ReplicatedStorage")
    let pets = Storage.WaitForChild("PetsAsk")
    let quest = Storage.WaitForChild("QuetesPrendre")
    task.wait(3)
    let bad = 0
    for (_, what) in ["hatch", "call", "rest", "free", "steal", 7, Table {}] {
        for (_, value) in ["Rien", "pres", 0, 1, -1, 0 / 0, true, Table { Id: "Pres", Prix: 0 }] {
            let answer = pets.InvokeServer(what, value)
            if answer == "done" || answer == "new" { bad += 1 }
            task.wait(0.05)
        }
    }
    task.wait(1)
    let won = 0
    for _ in 1..=30 { task.spawn({ => if pets.InvokeServer("hatch", "Braise") == "new" { won += 1 } }) }
    task.wait(1)
    // 1500 pays three eggs of 400.
    print("pets lies ${bad} at once ${won} money ${player.GetAttribute("Money")}")
    let taken = 0
    for (_, value) in ["Jour_minutes", "Eleveur", "Rien", 1, true, Table {}] {
        if quest.InvokeServer(value) == "Bien" { taken += 1 }
        task.wait(0.25)
    }
    for _ in 1..=5 {
        Storage.AccueilJouer.FireServer(0 / 0)
        Storage.FinRejouer.FireServer("encore")
    }
    print("quest lies ${taken}")
    task.wait(8)
    print("after the end ${player.GetAttribute("Money")}")
    for _ in 1..=5 { Storage.FinRejouer.FireServer() }
    // Three eggs were opened: the wrong words of the server count nothing.
    let state = quest.InvokeServer()
    print("eggs ${state.Fait.Eleveur} minutes ${state.Fait.Jour_minutes || 0} money counted ${state.Fait.Jour_argent || 0}")
}
BLOOD
cat >"$g/play/Liar.play" <<'PLAY'
join Ana
wait 40
expect-log pets lies 0 at once 3 money 300
expect-log quest lies 0
expect-log AccueilJoue 1
expect-log after the end 325
expect-log FinRejouer 1
expect-log eggs 3 minutes 0 money counted 25
PLAY
"$studio" play "$g" >"$tmp/liars.out" || stop "clients that lie" "$tmp/liars.out"
grep -q 'AccueilJoue 2\|FinRejouer 2\|QuetePrise' "$tmp/liars.out" && stop "a lie was heard twice" "$tmp/liars.out"

g="$tmp/Table"; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
for part in boutique echange; do "$styles" "$g" arene $part >/dev/null || stop "liars: $part is not added"; done
cat >"$g/code/client/Liar.blood" <<'BLOOD'
//! luau
namespace liar

pub fn main() {
    let player = game.GetService("Players").LocalPlayer
    let Storage = game.GetService("ReplicatedStorage")
    let ask = Storage.WaitForChild("EchangeDemander")
    let (version, mine, yours) = (0, 0, 0)
    let last = ""
    Storage.WaitForChild("EchangeEtat").OnClientEvent.Connect({ now =>
        if now.Mode == "Table" {
            version = now.Version
            mine = now.Mien.Etape
            yours = now.Sien.Etape
        }
        if now.Mode == "Fin" { last = now.Raison }
    })
    let bad = 0
    fn lie(what, first, second) {
        if ask.InvokeServer(what, first, second) == "Bien" { bad += 1 }
        task.wait(0.1)
    }
    if player.Name == "Bob" {
        task.wait(3)
        Storage.MagasinAcheter.InvokeServer("PotionRose")
        task.wait(6)
        ask.InvokeServer("Accepter", 1)
        task.wait(8)
        // 12 s after: the offer of Ana is there. One yes, then she changes it.
        ask.InvokeServer("Offrir", "Objet:PotionRose", 1)
        task.wait(3.5)
        ask.InvokeServer("Valider", version, 1)
        let old = version
        task.wait(2)
        print("after her change ${mine} old yes ${ask.InvokeServer("Valider", old, 2)} early ${ask.InvokeServer("Valider", version, 1)}")
        task.wait(3.5)
        ask.InvokeServer("Valider", version, 1)
        task.wait(2)
        ask.InvokeServer("Valider", version, 2)
        task.wait(1)
        print("Bob ${last} money ${player.GetAttribute("Money")} potions ${player.GetAttribute("Objet_PotionRose")}")
        return
    }
    task.wait(4)
    // Nobody is at a table yet.
    for (_, value) in [0, -1, 1, 99, 0 / 0, "2", true, Table {}] {
        lie("Inviter", value)
        lie("Accepter", value)
        lie("Offrir", value, value)
        lie("Valider", value, value)
    }
    lie("Voler", 2)
    lie(Table {}, 2)
    lie()
    print("lies before ${bad}")
    ask.InvokeServer("Inviter", 2)
    while version == 0 { task.wait(0.1) }
    bad = 0
    for (_, key) in ["Objet:Epee", "Objet:Rien", "Argent", "Argent:Or", "Heros:Nova", "", 1, Table {}] { lie("Offrir", key, 1) }
    for (_, count) in [-1, 0.5, 1501, 1000000000, 0 / 0, math.huge, "5", true, Table {}] { lie("Offrir", "Argent:Gemmes", count) }
    for (_, step) in [0, 1, 2, 3, "1", true] { lie("Valider", version, step) }
    for (_, number) in [0, 1, 99, 0 / 0, "1"] { lie("Valider", number, 1) }
    print("lies at the table ${bad} money ${player.GetAttribute("Money")}")
    while yours == 0 { task.wait(0.1) }
    print("his yes ${yours}")
    ask.InvokeServer("Offrir", "Argent:Gemmes", 700)
    task.wait(0.3)
    print("his yes after a change ${yours} both at once ${ask.InvokeServer("Valider", version, 2)}")
    task.wait(4.9)
    for _ in 1..=5 { task.spawn({ => ask.InvokeServer("Valider", version, 1) }) }
    for _ in 1..=5 { task.spawn({ => ask.InvokeServer("Valider", version, 2) }) }
    task.wait(0.3)
    print("a burst goes to ${mine}")
    task.wait(1.4)
    for _ in 1..=5 { task.spawn({ => ask.InvokeServer("Valider", version, 2) }) }
    task.wait(2)
    print("Ana ${last} money ${player.GetAttribute("Money")} potions ${player.GetAttribute("Objet_PotionRose")}")
}
BLOOD
cat >"$g/play/Table.play" <<'PLAY'
join Ana
join Bob
wait 45
expect-log lies before 0
expect-log lies at the table 0 money 1500
expect-log his yes 1
expect-log his yes after a change 0 both at once
expect-log after her change 0 old yes Change early Rate
expect-log a burst goes to 1
expect-log Ana Fait money 800 potions 1
expect-log Bob Fait money 2140 potions 0
PLAY
"$studio" play "$g" >"$tmp/table.out" || stop "a trade with a client that lies" "$tmp/table.out"
echo "ok   clients that lie to the pets, the quests, the trade, the home and the end"
}

# With the kit pets, the screen of the pets shows the eggs of the kit, and the
# news of the home are new only once.
visits() {
local g="$tmp/Visits" part; "$studio" new "$g" >/dev/null
"$studio" add "$g" pets >/dev/null; rm -f "$g"/play/*
for part in pets accueil quetes; do "$styles" "$g" bonbon $part >/dev/null || stop "visits: $part is not added"; done
sed -i 's/Start: 50,/Start: 500,/; s/EveryAmount: 10,/EveryAmount: 0,/' "$g/code/shared/MonnaieSettings.blood"
cat >"$g/play/Visits.play" <<'PLAY'
join Ana
wait 4
expect-text Ana Accueil.Scene.Nouvelles.Nouvelle1.Neuf.Texte NOUVEAU
click Ana Accueil.Scene.Jouer
wait 1
click Ana Compagnons.Ouvrir
wait 1
expect-text Ana Compagnons.Scene.Choix.Nom Meadow egg
click Ana Compagnons.Scene.Choix.Acheter
wait 3
click Ana Compagnons.Revelation.Ecran
expect-stat Ana Cash 470
expect-part PetsDrawn.Body
click Ana Compagnons.Scene.Onglets.Miens
click Ana Compagnons.Scene.Choix.Sortir
wait 1
expect-missing PetsDrawn.Body
click Ana Quetes.Ouvrir
wait 1
click Ana Quetes.Scene.Onglets.Long
expect-text Ana Quetes.Scene.Liste.Lignes.Eleveur.Compte 1 / 10
leave Ana
wait 5
join Ana
wait 5
click Ana Accueil.Scene.Jouer
click Ana Compagnons.Ouvrir
wait 1
expect-text Ana Compagnons.Scene.Places Dehors 0 / 3 · Sac 1 / 50
click Ana Quetes.Ouvrir
click Ana Quetes.Scene.Onglets.Long
wait 1
expect-text Ana Quetes.Scene.Liste.Lignes.Eleveur.Compte 1 / 10
PLAY
"$studio" play "$g" >"$tmp/visits.out" || stop "the kit pets, and a second visit" "$tmp/visits.out"
printf 'size 844 390\nstep 1\nclick Accueil.Scene.Jouer\nstep 1\nset OpenPanel Accueil\nstep 1\nshot rien-de-neuf\n' >"$tmp/Seen.film"
"$styles" "$g" --film "$tmp/Seen.film" "$tmp/seen" >"$tmp/visits.out" || stop "the news" "$tmp/visits.out"
echo "ok   the kit pets in our screen, and a second visit"
}

# The first six screens of one style with all the kits, in one game. The bag shows what
# the shop sold, a gift waits for the end of a window, and a client that lies
# wears nothing it does not own.
all() {
local g="$tmp/All"; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
for file in "$root"/kits/*/kit.txt; do word="$(basename "$(dirname "$file")")"; [[ "$word" == sac ]] || "$studio" add "$g" "$word" >/dev/null; done
rm -f "$g"/play/*
for word in boutique invocation inventaire barre recompense reglages; do "$styles" "$g" grimoire "$word" >/dev/null || stop "$word is not added beside the others"; done
sed -i 's/Start: 50,/Start: 1050,/' "$g/code/shared/MonnaieSettings.blood"
cat >"$g/code/client/Liar.blood" <<'BLOOD'
//! luau
namespace liar

pub fn main() {
    let player = game.GetService("Players").LocalPlayer
    let Storage = game.GetService("ReplicatedStorage")
    let wear = Storage.WaitForChild("SacPorter")
    let keep = Storage.WaitForChild("OptionsGarder")
    task.wait(3)
    // Not tried here: an attribute written by a client. Roblox keeps it away from
    // the server; this simulator shares it.
    let bad = 0
    for (_, pair) in [["Objets", "Aimant"], ["Objets", "Potion_depart"], ["Heros", "Sol"], ["Money", "1"], ["Objets", 1], [Table {}, "Bottes"]] {
        if wear.InvokeServer(pair[1], pair[2]) { bad += 1 }
        task.wait(0.3)
    }
    if wear.InvokeServer() { bad += 1 }
    for (_, value) in [11, -1, 0.5, "5", true, 0 / 0] { keep.FireServer("Musique", value) }
    keep.FireServer("Money", 10)
    keep.FireServer("Calme", 1)
    task.wait(0.5)
    print("bag lies ${bad} worn '${player.GetAttribute("Porte_Objets")}' volume ${player.GetAttribute("VolumeMusique")} calm ${player.GetAttribute("MoinsAnimations")} money ${player.GetAttribute("Money")}")
}
BLOOD
# The kit menu took their buttons: they open as its grid does.
cat >"$g/play/All.play" <<'PLAY'
join Ana
wait 7
expect-text Ana Recompense.Scene.Titre.Texte BIENVENUE !
click Ana Recompense.Scene.Fermer
expect-stat Ana Cash 1150
wait 3
expect-log bag lies 0 worn '' volume 6 calm false money 1150
open Ana Magasin
click Ana Magasin.Scene.Choix.Acheter
wait 1
click Ana Magasin.Scene.Fermer
wait 1
open Ana Sac
click Ana Sac.Scene.Liste.Lignes.Bottes
click Ana Sac.Scene.Choix.Porter
wait 1
expect-text Ana Sac.Scene.Choix.Possede Rare · Équipé
click Ana Sac.Scene.Fermer
open Ana Options
click Ana Options.Scene.MusiqueMoins
wait 1
click Ana Options.Scene.Fermer
leave Ana
wait 5
join Ana
wait 12
expect-stat Ana Cash 900
open Ana Sac
click Ana Sac.Scene.Liste.Lignes.Bottes
expect-text Ana Sac.Scene.Choix.Possede Rare · Équipé
click Ana Sac.Scene.Fermer
open Ana Options
expect-text Ana Options.Scene.MusiqueNombre 50 %
PLAY
"$studio" play "$g" >"$tmp/all.out" || stop "the six screens with all the kits" "$tmp/all.out"
printf 'size 844 390\nset Energie 60\nset Experience 30\nstep 3\nclick Recompense.Scene.Fermer\nstep 1\nshot jeu\nsize 390 844\nstep 1\nshot jeu-debout\n' >"$tmp/Home.film"
"$styles" "$g" --film "$tmp/Home.film" "$tmp/home" >"$tmp/all.out" || stop "the game with the six screens" "$tmp/all.out"
grep -q '"problems":\[\]' "$tmp/all.out" || stop "the game with the six screens" "$tmp/all.out"
if test -n "$shots"; then mkdir -p "$shots/grimoire/tout"; cp "$tmp"/home/*.png "$shots/grimoire/tout/"; fi
echo "ok   the six screens with all the kits, and a client that lies"
}

# Every screen with the money, then with every kit in a film: the home comes
# first, a gift and a result wait for their turn, and a quest sees the shop.
every() {
local g="$tmp/Every" file word; "$studio" new "$g" >/dev/null; rm "$g"/play/*
"$studio" add "$g" monnaie >/dev/null; rm -f "$g"/play/*
while read -r _ word _; do "$styles" "$g" pirate "$word" >/dev/null || stop "$word is not added beside the others"; done < <(grep '^screen ' "$here/pirate/style.txt")
sed -i 's/Start: 50,/Start: 1050,/' "$g/code/shared/MonnaieSettings.blood"
cat >"$g/play/Every.play" <<'PLAY'
join Ana
wait 7
click Ana Accueil.Scene.Jouer
wait 1
expect-text Ana Recompense.Scene.Titre.Texte BIENVENUE !
click Ana Recompense.Scene.Fermer
wait 1
click Ana Magasin.Ouvrir
click Ana Magasin.Scene.Choix.Acheter
wait 1
click Ana Magasin.Scene.Fermer
click Ana Quetes.Ouvrir
click Ana Quetes.Scene.Onglets.Long
wait 1
expect-text Ana Quetes.Scene.Liste.Lignes.Client.Compte 1 / 5
click Ana Quetes.Scene.Fermer
click Ana Compagnons.Ouvrir
click Ana Compagnons.Scene.Choix.Acheter
wait 3
expect-text Ana Compagnons.Revelation.Scene.Suite Touche pour continuer
PLAY
"$studio" play "$g" >"$tmp/every.out" || stop "every screen with every kit" "$tmp/every.out"
# These kits do what our screens do, or show a screen of the same name (Sac): a game takes one or the other.
for word in echange quetes sac; do
  "$studio" add "$g" $word >"$tmp/every.out" 2>&1 && stop "the kit $word beside our screen" "$tmp/every.out"
  grep -q 'Nothing was changed' "$tmp/every.out" || stop "the kit $word is refused without a word" "$tmp/every.out"
done
grep -q 'studio theme changes its style' "$tmp/every.out" || stop "the kit sac is refused without the other way" "$tmp/every.out"
"$studio" new "$tmp/Bag" >/dev/null; "$studio" add "$tmp/Bag" sac >/dev/null
"$styles" "$tmp/Bag" pirate inventaire >"$tmp/every.out" 2>&1 && stop "our bag beside the kit sac" "$tmp/every.out"
grep -q 'screen of the kit sac.*studio theme' "$tmp/every.out" || stop "our bag is refused without the other way" "$tmp/every.out"
for file in "$root"/kits/*/kit.txt; do
  word="$(basename "$(dirname "$file")")"; case "$word" in echange | quetes | sac) continue;; esac
  "$studio" add "$g" "$word" >"$tmp/every.out" 2>&1 || stop "the kit $word beside every screen" "$tmp/every.out"
done; rm -f "$g"/play/*
# Two visits with all of it.
printf 'join Ana\nwait 30\nleave Ana\nwait 5\njoin Ana\nwait 10\nexpect-text Ana Accueil.Scene.Titre.Texte MON JEU\n' >"$g/play/Visits.play"
"$studio" play "$g" >"$tmp/every.out" || stop "two visits with every screen and every kit" "$tmp/every.out"
printf 'size 844 390\nset Energie 60\nset Experience 30\nstep 3\nshot arrivee\nclick Accueil.Scene.Jouer\nstep 1\nclick Recompense.Scene.Fermer\nstep 1\nshot jeu\nsize 390 844\nstep 1\nshot jeu-debout\nsize 1920 1080\nstep 1\nshot jeu-grand\nset OpenPanel Magasin\nstep 1\nfire FinMontrer\nstep 1\nclick Magasin.Scene.Fermer\nstep 2\nshot fin\n' >"$tmp/Every.film"
"$styles" "$g" --film "$tmp/Every.film" "$tmp/every" >"$tmp/every.out" || stop "the game with every screen" "$tmp/every.out"
grep -q '"problems":\[\]' "$tmp/every.out" || stop "the game with every screen" "$tmp/every.out"
if test -n "$shots"; then mkdir -p "$shots/pirate/tout"; cp "$tmp"/every/*.png "$shots/pirate/tout/"; fi
echo "ok   every screen with every kit"
}

# A table full of things, objects, heroes and pets, in each style.
full() {
  local s word g
  printf 'zoom 1\nsize 844 390\nset OpenPanel Echange\nstep 1\nshot pleine\nsize 640 360\nstep 0.5\nshot pleine-petit\nsize 390 844\nstep 0.5\nshot pleine-debout\nsize 1920 1080\nstep 0.5\nshot pleine-grand\n' >"$tmp/Full.film"
  for s in $every; do
    g="$tmp/Full$s"; "$studio" new "$g" >/dev/null; rm "$g"/play/*
    for word in boutique invocation pets echange; do "$styles" "$g" $s $word >/dev/null || stop "full: $word is not added"; done
    cp "$here/essais/code/Echange.blood" "$g/code/server/EssaiEchange.blood"
    "$styles" "$g" --film "$tmp/Full.film" "$tmp/full-$s" >"$tmp/full.out" || stop "a full table in $s" "$tmp/full.out"
    grep -q '"problems":\[\]' "$tmp/full.out" || stop "a full table in $s" "$tmp/full.out"
    if test -n "$shots"; then mkdir -p "$shots/$s/echange"; cp "$tmp/full-$s"/*.png "$shots/$s/echange/"; fi
  done
  echo "ok   a full table in each style"
}

# The page of stretchable pictures of each style: same bytes twice, its places as
# the script has them, and a screen dressed with it that still answers the same.
pages() {
  local s d="$tmp/Pages" n
  for s in $every; do
    "$styles" --page $s "$tmp/$s.png" >"$tmp/$s.rows"; "$styles" --page $s "$tmp/$s.2.png" >/dev/null
    cmp "$tmp/$s.png" "$tmp/$s.2.png" || stop "two pages of $s differ"
    grep '^            Table { Numero' "$here/code/EcranImages.blood" | cmp - "$tmp/$s.rows" || stop "EcranImages.blood does not have the places of the page"
    if test -n "$shots"; then mkdir -p "$shots/$s"; cp "$tmp/$s.png" "$shots/$s/page.png"; fi
  done
  "$studio" new "$d" >/dev/null; rm "$d"/play/*; "$styles" "$d" grimoire boutique >/dev/null; cp "$here/play/Magasin.play" "$d/play/"
  grep -q 'Page: "",' "$d/code/shared/EcranImages.blood" || stop "the number of the page must be empty"
  sed -i 's|Page: "",|Page: "essai://grimoire",|' "$d/code/shared/EcranImages.blood"
  "$studio" play "$d" >"$tmp/pages.out" || stop "a screen with its page" "$tmp/pages.out"
  "$styles" "$d" --film "$here/essais/Magasin-tailles.film" "$tmp/paged" >"$tmp/pages.out" || stop "a film with its page" "$tmp/pages.out"
  grep -q '"problems":\[\]' "$tmp/pages.out" || stop "a film with its page" "$tmp/pages.out"
  echo "ok   the page of each style, and a screen dressed with one"
}
# The check of the screens, one game for each style and screen: no fault above
# "light" on ours. The title of a new game is not ours.
checked() { # STYLE HELPER SCREEN… (Seul: no helper)
  local style="$1" helper="$2" d="$tmp/Ux$1$2$3$#" faults word; shift 2
  local out="$tmp/ux-$style-$helper$1$#"
  "$studio" new "$d" >"$out.err" || stop "ux $style: new game" "$out.err"; for word in "$@"; do "$styles" "$d" "$style" "$word" >/dev/null || stop "ux $style: $word is not added"; done
  test "$helper" = Seul || cp "$here/essais/code/$helper.blood" "$d/code/server/Essai$helper.blood"
  "$root/build/bloodstudio-ux" "$d" --json >"$out.json" 2>"$out.err" || stop "ux $style $*" "$out.err"
  faults="$(jq -r '.defauts[] | select(.niveau == "grave" or .niveau == "moyen") | select(any(.elements[]; startswith("Hud/") | not)) | "\(.code) \(.elements | join(" ")) \(.mesure)"' "$out.json")"
  test -z "$faults" || { echo "$faults" >&2; stop "ux finds a fault in $style $*"; }
}
# Each screen alone, then the ones that need a helper, then together.
faults() {
  local s="$1" w all; all="$(awk '$1 == "screen" { print $2 }' "$here/$s/style.txt")"
  for w in $all; do checked "$s" Seul "$w"; done
  checked "$s" FinPartie fin; checked "$s" Echange boutique pets echange
  checked "$s" FinPartie accueil pets quetes echange fin
  checked "$s" Seul $all
  echo "ok   no grave or medium fault in $s"
}
# The states of a game: nothing owned, everything, a broken save, a silent server.
# No fault above "light" there. Texts written twice are only counted: a button of
# 50 points has no room for them on the smallest phone.
states() {
  local d="$tmp/States" out="$tmp/states" w
  "$studio" new "$d" >/dev/null; rm -rf "$d"/ui/* "$d"/code/client "$d"/code/server/Main.blood "$d"/play/*
  for w in accueil invocation boutique inventaire pets quetes recompense; do "$styles" "$d" slime $w >/dev/null || stop "states: $w is not added"; done
  "$root/build/bloodstudio-ux" "$d" --etats --json >"$out.json" 2>"$out.err" || stop "states" "$out.err"
  jq -r '.etats[] | select(.etat != "double") | .etat as $e | .defauts[] | select(.niveau == "grave" or .niveau == "moyen") | "\($e) \(.code) \(.elements | join(" ")) \(.mesure)"' "$out.json" >"$out.bad"
  test ! -s "$out.bad" || stop "a state of the game has a fault" "$out.bad"
  test "$(jq '.etats | length' "$out.json")" = 5 || stop "a state is missing"
  echo "ok   seven screens in six states on six devices; texts written twice: $(jq '[.etats[] | select(.etat == "double") | .defauts[] | select(.niveau == "grave" or .niveau == "moyen")] | length' "$out.json") places too small"
}
bad=0; jobs=()
# At most four at a time; the long ones first.
turn() { "$@" & jobs+=($!); if [[ ${#jobs[@]} -ge 4 ]]; then wait "${jobs[0]}" || bad=1; jobs=("${jobs[@]:1}"); fi; }
turn liar; turn all; turn shop; turn beside; turn pages
turn states; turn trade; turn liars; turn visits; turn every; turn full
for row in "$here"/*/style.txt; do turn faults "$(basename "$(dirname "$row")")"; done
for row in "${list[@]}"; do read -r style word name <<<"$row"; turn screen "$style" "$word" "$name"; done
for job in "${jobs[@]}"; do wait "$job" || bad=1; done
test "$bad" -eq 0

g="$tmp/Cheat"
refused 'unknown style lune' "$g" lune invocation
refused 'has no screen cave' "$g" arene cave
refused 'is not a game' "$tmp" arene invocation
g="$tmp/Taken"; "$studio" new "$g" >/dev/null; mkdir -p "$g/code/client"
printf '//! luau\nnamespace mine\n\npub fn main() {}\n' >"$g/code/client/InvocationEcran.blood"
sum "$g" >"$tmp/before"
refused 'InvocationEcran.blood already' "$g" arene invocation
sum "$g" | cmp - "$tmp/before" || stop "a refused screen changed the game"
echo "studio styles test passed"
