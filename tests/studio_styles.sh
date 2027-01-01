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
  cp "$here/play/$3.play" "$d/play/"
  "$studio" build "$d" >"$out" || stop "$one: build" "$out"; "$studio" build "$d" | cmp - "$out" || stop "$one: two builds differ"
  lune run "$root/tests/studio_place.luau" "$d/build/$(basename "$d").rbxl" >/dev/null || stop "$one: the place does not open"
  "$studio" play "$d" >"$out" || stop "$one: play" "$out"; "$studio" play "$d" | cmp - "$out" || stop "$one: two plays differ"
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

# The six screens of one style with all the kits, in one game. The bag shows what
# the shop sold, a gift waits for the end of a window, and a client that lies
# wears nothing it does not own.
all() {
local g="$tmp/All"; "$studio" new "$g" >/dev/null; rm "$g"/play/*; mkdir -p "$g/code/client"
for file in "$root"/kits/*/kit.txt; do "$studio" add "$g" "$(basename "$(dirname "$file")")" >/dev/null; done
rm -f "$g"/play/*
while read -r _ word _; do "$styles" "$g" grimoire "$word" >/dev/null || stop "$word is not added beside the others"; done < <(grep '^screen ' "$here/grimoire/style.txt")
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
cat >"$g/play/All.play" <<'PLAY'
join Ana
wait 7
expect-text Ana Recompense.Scene.Titre.Texte BIENVENUE !
click Ana Recompense.Scene.Fermer
expect-stat Ana Cash 1150
wait 3
expect-log bag lies 0 worn '' volume 6 calm false money 1150
click Ana Magasin.Ouvrir
click Ana Magasin.Scene.Choix.Acheter
wait 1
click Ana Magasin.Scene.Fermer
wait 1
click Ana Sac.Ouvrir
click Ana Sac.Scene.Liste.Lignes.Bottes
click Ana Sac.Scene.Choix.Porter
wait 1
expect-text Ana Sac.Scene.Choix.Possede Rare · Équipé
click Ana Sac.Scene.Fermer
click Ana Options.Ouvrir
click Ana Options.Scene.MusiqueMoins
wait 1
click Ana Options.Scene.Fermer
leave Ana
wait 5
join Ana
wait 12
expect-stat Ana Cash 900
click Ana Sac.Ouvrir
click Ana Sac.Scene.Liste.Lignes.Bottes
expect-text Ana Sac.Scene.Choix.Possede Rare · Équipé
click Ana Sac.Scene.Fermer
click Ana Options.Ouvrir
expect-text Ana Options.Scene.MusiqueNombre 50 %
PLAY
"$studio" play "$g" >"$tmp/all.out" || stop "the six screens with all the kits" "$tmp/all.out"
printf 'size 844 390\nset Energie 60\nset Experience 30\nstep 3\nclick Recompense.Scene.Fermer\nstep 1\nshot jeu\nsize 390 844\nstep 1\nshot jeu-debout\n' >"$tmp/Home.film"
"$styles" "$g" --film "$tmp/Home.film" "$tmp/home" >"$tmp/all.out" || stop "the game with the six screens" "$tmp/all.out"
grep -q '"problems":\[\]' "$tmp/all.out" || stop "the game with the six screens" "$tmp/all.out"
if test -n "$shots"; then mkdir -p "$shots/grimoire/tout"; cp "$tmp"/home/*.png "$shots/grimoire/tout/"; fi
echo "ok   the six screens with all the kits, and a client that lies"
}

# The page of stretchable pictures of each style: same bytes twice, its places as
# the script has them, and a screen dressed with it that still answers the same.
pages() {
  local s d="$tmp/Pages" n
  for s in arene bonbon grimoire pirate; do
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
  echo "ok   the pages of four styles, and a screen dressed with one"
}
# The check of the screens, one game for each style and screen: no fault above
# "light" on ours. The title of a new game is not ours.
checked() {
  local d="$tmp/Ux$1$2" faults
  "$studio" new "$d" >/dev/null; "$styles" "$d" "$1" "$2" >/dev/null
  "$root/build/bloodstudio-ux" "$d" --json >"$tmp/ux-$1-$2.json" 2>"$tmp/ux-$1-$2.err" || stop "ux $1 $2" "$tmp/ux-$1-$2.err"
  faults="$(jq -r '.defauts[] | select(.niveau == "grave" or .niveau == "moyen") | select(any(.elements[]; startswith("Hud/") | not)) | "\(.code) \(.elements | join(" ")) \(.mesure)"' "$tmp/ux-$1-$2.json")"
  test -z "$faults" || { echo "$faults" >&2; stop "ux finds a fault in $1 $2"; }
}
faults() {
  local s w
  for s in "$@"; do for w in invocation boutique inventaire barre recompense reglages; do checked $s $w; done; done
  echo "ok   no grave or medium fault in $*"
}
bad=0; jobs=()
# At most four at a time; the long ones first.
turn() { "$@" & jobs+=($!); if [[ ${#jobs[@]} -ge 4 ]]; then wait "${jobs[0]}" || bad=1; jobs=("${jobs[@]:1}"); fi; }
turn liar; turn all; turn shop; turn beside; turn pages
turn faults arene bonbon; turn faults grimoire pirate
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
