#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# `studio context` on an invented game of 500 scripts and 1.5 MB. The generator
# writes down every link it creates, so the answers are compared with the truth
# and not with themselves. Prints what an agent reads with and without it.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$HOME/.blood-studio/bin:$root/build/tools:$PATH" LC_ALL=C.UTF-8
studio="$root/build/studio"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
# The command must come from these sources, whoever built it before.
(cd "$root/studio" && blood build --release forge.main --opt 3 -o "$studio") >"$tmp/built" 2>&1 || { cat "$tmp/built" >&2; exit 1; }
game="$tmp/Comet"
fail() { echo "FAILED: $1" >&2; [[ -f "${2:-}" ]] && head -c 3000 "$2" >&2; exit 1; }
ask() { local out="$1"; shift; "$studio" context "$game" "$@" >"$out" || fail "context $* : exit status $?" "$out"; }
has() { grep -qF -- "$2" "$1" || fail "missing: $2" "$1"; }

# ---- The game ----
systems="Shop Inventory Pets Quests Combat Trade Daily Codes Garden Fishing Mining Race Boss Housing Guild Music Weather Tutorial Medal Gift Portal Stats Options Vehicle"
rep=src/ReplicatedStorage srv=src/ServerScriptService cli=src/StarterPlayer/StarterPlayerScripts
mkdir -p "$game/$rep/Shared" "$game/$srv/Core" "$game/$cli/Core" "$game/src/Workspace/"{Doors,Lamps,Places}
for s in $systems; do mkdir -p "$game/$rep/$s" "$game/$srv/$s" "$game/$cli/$s"; done
echo 'name Comet' >"$game/studio.game"
# needs.txt: script<TAB>module. events.txt: event<TAB>who fires<TAB>who listens<TAB>style
awk -v game="$game" -v out="$tmp" -v systems="$systems" -v rep="$rep" -v srv="$srv" -v cli="$cli" '
function put(text) { printf "%s\n", text > file }
function start(path) { if (file != "") close(file); path_now = path; file = game "/" path; made++ }
function needs(module) { print path_now "\t" module > (out "/needs.txt") }
# Ordinary code that has nothing to do with the task: most of what an agent reads for nothing.
function filler(name, count,   i) {
  count = int(count * 1.5)
  for (i = 1; i <= count; i++) {
    put(""); put("-- Étape " i " du traitement de " name ".")
    put("local function step" i "(list, limit)")
    put("\tlocal total, kept = 0, {}")
    put("\tfor index, entry in ipairs(list) do")
    put("\t\tlocal weight = (entry.weight or " i ") * " (i * 7 % 13 + 1) " + index % " (i + 2))
    put("\t\tif weight > limit then")
    put("\t\t\ttable.insert(kept, { index = index, weight = weight, label = string.format(\"%d/%d\", index, #list) })")
    put("\t\telseif entry.locked then")
    put("\t\t\ttotal -= weight")
    put("\t\tend")
    put("\t\ttotal += weight")
    put("\tend")
    put("\treturn total, kept")
    put("end")
  }
}
BEGIN {
  n = split(systems, S, " ")
  tree = game "/tree.txt"
  print "ReplicatedStorage\tReplicatedStorage\nReplicatedStorage/Remotes\tFolder" > tree
  for (i = 1; i <= n; i++) {
    s = S[i]; style = i % 4; event = s "Request"; done = s "Done"
    print "ReplicatedStorage/Remotes/" event "\tRemoteEvent\nReplicatedStorage/Remotes/" done "\tRemoteEvent" > tree
    print "StarterGui/" s "Gui\tScreenGui\nStarterGui/" s "Gui/Open\tTextButton" > tree

    start(rep "/" s "/" s "Config.luau"); config = path_now
    put("-- Réglages de " s "."); put("local " s "Config = {"); put("\tcooldown = " i ","); put("\tmaximum = " i * 10 ","); put("\tprice" s " = " i * 25 ","); put("}")
    filler(s "Config", 7); put("return " s "Config")

    start(rep "/" s "/" s "Rules.luau"); rules = path_now
    put("-- Règles de " s ", sans appel à Roblox."); put("local Config = require(script.Parent." s "Config)"); needs(config)
    put("local Rules = {}"); filler(s "Rules", 7)
    put("function Rules.can" s "(profile, amount)"); put("\treturn amount <= Config.maximum and profile.Coins >= Config.price" s " * amount"); put("end")
    put("function Rules.cost" s "(amount)"); put("\treturn Config.price" s " * amount"); put("end"); put("return Rules")

    start(rep "/" s "/" s "Types.luau"); put("--!strict"); put("export type " s "Item = { id: string, count: number }"); filler(s "Types", 6); put("return {}")

    start(srv "/" s "/" s "Service.luau"); service = path_now
    put("-- Le serveur décide de tout pour " s ".")
    put("local ServerScriptService = game:GetService(\"ServerScriptService\")"); put("local ReplicatedStorage = game:GetService(\"ReplicatedStorage\")")
    put("local Data = require(ServerScriptService.Core.DataService)"); needs(srv "/Core/DataService.luau")
    put("local Rules = require(ReplicatedStorage:WaitForChild(\"" s "\"):WaitForChild(\"" s "Rules\"))"); needs(rules)
    put("local Service = {}"); filler(s "Service", 8)
    put("function Service.do" s "(player, amount)"); put("\tlocal profile = Data.get(player)"); put("\tif not Rules.can" s "(profile, amount) then return false end")
    put("\tprofile.Coins -= Rules.cost" s "(amount)")
    if (i % 5 == 0) put("\tplayer.leaderstats.Coins.Value = profile.Coins")
    put("\tplayer:SetAttribute(\"" s "Count\", amount)"); put("\treturn true"); put("end"); put("return Service")

    start(srv "/" s "/" s "Server.server.luau"); server = path_now
    put("-- Reçoit les demandes de " s ".")
    put("local ReplicatedStorage = game:GetService(\"ReplicatedStorage\")")
    put("local Service = require(script.Parent." s "Service)"); needs(service); filler(s "Server", 6)
    if (style == 2) { put("local Remotes = require(ReplicatedStorage.Shared.Remotes)"); needs(rep "/Shared/Remotes.luau") }
    if (style == 3) { put("local Net = require(ReplicatedStorage.Shared.Net)"); needs(rep "/Shared/Net.luau") }
    if (style == 0) put("ReplicatedStorage.Remotes." event ".OnServerEvent:Connect(function(player, amount)")
    if (style == 1) { put("local request = ReplicatedStorage:WaitForChild(\"Remotes\"):WaitForChild(\"" event "\")"); put("request.OnServerEvent:Connect(function(player, amount)") }
    if (style == 2) put("Remotes." event ".OnServerEvent:Connect(function(player, amount)")
    if (style == 3) put("Net.listen(\"" event "\", function(player, amount)")
    put("\tif typeof(amount) ~= \"number\" then return end")
    put("\tif Service.do" s "(player, amount) then ReplicatedStorage.Remotes." done ":FireClient(player, amount) end"); put("end)")

    start(srv "/" s "/" s "Admin.luau")
    put("-- Commandes des modérateurs pour " s "."); put("local Service = require(script.Parent:FindFirstChild(\"" s "Service\"))"); needs(service)
    filler(s "Admin", 7); put("return function(player) return Service.do" s "(player, 1) end")

    start(srv "/" s "/" s "Checks.luau"); filler(s "Checks", 7); put("return step1")

    start(cli "/" s "/" s "View.luau"); view = path_now
    put("-- Affiche " s "."); put("local player = game:GetService(\"Players\").LocalPlayer"); put("local gui = player:WaitForChild(\"PlayerGui\"):WaitForChild(\"" s "Gui\")")
    put("local View = {}"); filler(s "View", 8); put("function View.show" s "(amount)"); put("\tgui.Open.Text = tostring(amount)"); put("\tgui.Enabled = true"); put("end"); put("return View")

    start(cli "/" s "/" s "Controller.client.luau"); controller = path_now
    put("-- Le bouton de " s "."); put("local ReplicatedStorage = game:GetService(\"ReplicatedStorage\")"); put("local View = require(script.Parent." s "View)"); needs(view); filler(s "Controller", 6)
    if (style == 2) { put("local Remotes = require(ReplicatedStorage.Shared.Remotes)"); needs(rep "/Shared/Remotes.luau") }
    if (style == 3) { put("local Net = require(ReplicatedStorage.Shared.Net)"); needs(rep "/Shared/Net.luau") }
    put("local function press" s "()")
    if (style == 0) put("\tReplicatedStorage.Remotes." event ":FireServer(1)")
    if (style == 1) { put("\tlocal folder = ReplicatedStorage:WaitForChild(\"Remotes\")"); put("\tlocal request = folder[\"" event "\"]"); put("\trequest:FireServer(1)") }
    if (style == 2) put("\tRemotes." event ":FireServer(1)")
    if (style == 3) put("\tNet.send(\"" event "\", 1)")
    put("end"); put("script.Parent.Parent.Core.Press." s ".Event:Connect(press" s ")")
    put("ReplicatedStorage.Remotes." done ".OnClientEvent:Connect(View.show" s ")")
    print event "\t" controller "\t" server "\t" style > (out "/events.txt")
    print done "\t" server "\t" controller "\t0" > (out "/events.txt")

    start(cli "/" s "/" s "Input.luau"); filler(s "Input", 7); put("return step2")
  }
  # Shared code: hubs, a wrapper with names in quotes, a computed require.
  start(rep "/Shared/Remotes.luau"); put("-- Tous les événements réseau."); put("local folder = game:GetService(\"ReplicatedStorage\"):WaitForChild(\"Remotes\")"); put("return {")
  for (i = 1; i <= n; i++) put("\t" S[i] "Request = folder:WaitForChild(\"" S[i] "Request\"),"); put("}")
  start(rep "/Shared/Net.luau"); put("-- Envoie et reçoit un événement par son nom."); put("local folder = game:GetService(\"ReplicatedStorage\").Remotes"); put("local Net = {}")
  put("function Net.send(name, ...)"); put("\tfolder[name]:FireServer(...)"); put("end"); put("function Net.listen(name, action)"); put("\tfolder:WaitForChild(name).OnServerEvent:Connect(action)"); put("end"); put("return Net")
  start(rep "/Shared/Format.luau"); put("local Format = {}"); filler("Format", 9); put("function Format.coins(n) return n .. \" pièces\" end"); put("return Format")
  start(rep "/Shared/Clock.luau"); filler("Clock", 9); put("return { now = os.clock }")
  start(srv "/Core/DataService.luau"); put("-- Sauvegarde des joueurs."); put("local store = game:GetService(\"DataStoreService\"):GetDataStore(\"Players_v1\")"); put("local profiles = {}"); put("local Data = {}"); filler("Data", 9)
  put("function Data.get(player)"); put("\treturn profiles[player]"); put("end"); put("function Data.load(player)"); put("\tprofiles[player] = store:GetAsync(player.UserId) or { Coins = 0 }"); put("end")
  put("function Data.save(player)"); put("\tstore:SetAsync(player.UserId, profiles[player])"); put("end"); put("return Data")
  start(srv "/Core/Leaderstats.server.luau"); put("-- Crée les compteurs du tableau des scores."); put("local Data = require(script.Parent.DataService)"); needs(srv "/Core/DataService.luau")
  put("game:GetService(\"Players\").PlayerAdded:Connect(function(player)"); put("\tData.load(player)"); put("\tlocal board = Instance.new(\"Folder\")"); put("\tboard.Name = \"leaderstats\""); put("\tboard.Parent = player")
  put("\tlocal coins = Instance.new(\"IntValue\")"); put("\tcoins.Name = \"Coins\""); put("\tcoins.Value = Data.get(player).Coins"); put("\tcoins.Parent = board"); put("end)")
  start(srv "/Core/Loader.server.luau"); put("-- Démarre tous les services."); put("for _, folder in script.Parent.Parent:GetChildren() do"); put("\tfor _, item in folder:GetChildren() do"); put("\t\tif item:IsA(\"ModuleScript\") then require(item) end"); put("\tend"); put("end")
  start(srv "/Core/Broken.server.luau"); put("-- Script abîmé."); put("local function lost()"); put("\tprint(\"ShopRequest\""); put("end")
  start(cli "/Core/Hud.client.luau"); put("-- Affiche les pièces en haut de l’écran."); put("local player = game:GetService(\"Players\").LocalPlayer"); put("local Format = require(game:GetService(\"ReplicatedStorage\").Shared.Format)"); needs(rep "/Shared/Format.luau")
  filler("Hud", 8); put("local coins = player:WaitForChild(\"leaderstats\"):WaitForChild(\"Coins\")"); put("coins.Changed:Connect(function()"); put("\tprint(Format.coins(coins.Value))"); put("end)")
  start(cli "/Core/Sounds.client.luau"); filler("Sounds", 9)
  # 120 copies of a door and 60 of a lamp, then ordinary scripts of the map.
  for (i = 1; i <= 120; i++) { start("src/Workspace/Doors/Door" i ".server.luau"); put("-- Une porte qui s’ouvre."); put("local door = script.Parent"); put("door.Touched:Connect(function(hit)"); put("\tif hit.Parent:GetAttribute(\"ShopCount\") then door.Transparency = 0.5 end"); put("end)") }
  for (i = 1; i <= 60; i++) { start("src/Workspace/Lamps/Lamp" i ".server.luau"); put("game:GetService(\"CollectionService\"):AddTag(script.Parent, \"Lamp\")") }
  extra = 500 - made
  for (i = 1; i <= extra; i++) { start("src/Workspace/Places/Place" i ".server.luau"); put("-- Lieu numéro " i "."); filler("Place" i, 8); put("workspace.Places.Place" i ".Color = Color3.new(1, 0, " i / extra ")") }
}'
count=$(find "$game/src" -name '*.luau' | wc -l)
bytes=$(find "$game/src" -name '*.luau' -print0 | xargs -0 cat | wc -c)
[[ $count -eq 500 ]] || fail "$count scripts instead of 500"
[[ $bytes -gt 1450000 && $bytes -lt 1700000 ]] || fail "$bytes bytes instead of about 1.5 MB"
find "$game" | sort >"$tmp/before"

# ---- Speed, and the same answer every time ----
speed() {
  local ms=() from i word
  for word in ShopServer "boutique prix" --map --zones; do
    for i in 1 2 3 4 5 6 7; do
      from=$(date +%s%N)
      if [[ $word == --zones ]]; then ask "$tmp/speed" --zones 6; else ask "$tmp/speed" "$word"; fi
      ms+=($((($(date +%s%N) - from) / 1000000)))
      if [[ $i -eq 1 ]]; then cp "$tmp/speed" "$tmp/first"; else cmp -s "$tmp/speed" "$tmp/first" || fail "$word: two different answers"; fi
    done
  done
  mapfile -t ms < <(printf '%s\n' "${ms[@]}" | sort -n)
  [[ ${ms[-1]} -lt 300 ]] || fail "slowest answer: ${ms[-1]} ms"
  echo "speed: 500 scripts, $bytes bytes, 28 answers: median ${ms[14]} ms, slowest ${ms[-1]} ms"
  find "$game" | sort | cmp -s - "$tmp/before" || fail "the command left files in the game"
}
speed

# ---- Every link of the game, one script at a time ----
one() { # a script: its modules, its users, nothing invented, and the size of the short answer
  local file="$1" out="$tmp/one.$BASHPID" wanted said
  "$studio" context "$game" "$file" --all >"$out"
  while IFS=$'\t' read -r from to; do
    if [[ $from == "$file" ]]; then grep -qF "  demande : $to l." "$out" || echo "MISSING $file requires $to"; fi
    if [[ $to == "$file" ]]; then grep -F '  utilisé par' "$out" | grep -qF " $from:" || echo "MISSING $file used by $from"; fi
  done <"$tmp/needs.txt"
  wanted=$(awk -F'\t' -v f="$file" '$1 == f' "$tmp/needs.txt" | sort -u | wc -l)
  said=$(grep -c '^  demande : ' "$out" || true)
  [[ $said -eq $wanted ]] || echo "WRONG $file: $said modules instead of $wanted"
  "$studio" context "$game" "$file" >"$out"
  [[ $(wc -m <"$out") -le 8000 ]] || echo "LONG $file: $(wc -m <"$out")"
  rm "$out"
}
export -f one
export studio game tmp
links() {
  tr '\t' '\n' <"$tmp/needs.txt" | sort -u >"$tmp/scripts"
  xargs -a "$tmp/scripts" -P 3 -I{} bash -c 'one {}' >"$tmp/links"
  [[ ! -s "$tmp/links" ]] || fail "links" "$tmp/links"
  echo "require: $(wc -l <"$tmp/needs.txt") links of $(wc -l <"$tmp/scripts") scripts, found from both ends, none invented"
}

# ---- Every event: who fires, who listens, and what is only a name ----
events() {
  local event from to style out="$tmp/event" sure=0 named=0
  while IFS=$'\t' read -r event from to style; do
    ask "$out" --who "$event" --all
    if [[ $style == 3 ]]; then
      # Net.send("PetsRequest"): said, and said to be uncertain.
      grep '^  cite le nom' "$out" | grep -F "~$from:" | grep -qF "~$to:" || fail "$event is not linked by its name" "$out"
      has "$out" '~ : relié par le nom seulement'
      named=$((named + 1))
    else
      grep '^  déclenche' "$out" | grep -qF " $from:" || fail "$event: who fires" "$out"
      grep '^  écoute' "$out" | grep -qF " $to:" || fail "$event: who listens" "$out"
      sure=$((sure + 1))
    fi
  done <"$tmp/events.txt"
  # A computed require and a broken script are said, never hidden.
  ask "$out" ShopService; has "$out" 'peut-être utilisé par (nom calculé) : ~src/ServerScriptService/Core/Loader.server.luau:4'
  ask "$out" Loader; has "$out" 'require calculé l.4'
  ask "$out" Broken; has "$out" 'PAS LU (ligne 4'
  ask "$out" --who ShopRequest; has "$out" 'ne sait pas lire : ~src/ServerScriptService/Core/Broken.server.luau:3'
  ask "$out" --map; has "$out" 'Scripts pas lus, liens manquants (1)'; has "$out" 'require calculés ou introuvables (1)'
  # Copies count once.
  ask "$out" --who ShopCount; has "$out" 'Door1.server.luau:4 [120 copies]'
  [[ $(grep -o 'Workspace/Doors' "$out" | wc -l) -eq 1 ]] || fail "copies are repeated" "$out"
  echo "events: $sure certain links, $named by their name only and marked as such"
}

# ---- Zones: no file twice, no file forgotten, and the count of what remains ----
zones() {
  local n cut said order out="$tmp/zones"
  for n in 2 6 9; do
    ask "$out$n" --zones "$n" --all
    awk '/^Zone /{z = $2} /^Ce qui relie/{z = 0} z && /^  src\//{print $1 "\t" z}' "$out$n" | sort >"$out.files"
    cut -f1 "$out.files" | cmp -s - <(cd "$game" && find src -name '*.luau' | sort) || fail "--zones $n: a file is missing or in two zones" "$out$n"
    [[ $(cut -f2 "$out.files" | sort -u | wc -l) -eq $n ]] || fail "--zones $n: an empty zone" "$out$n"
    # The links between zones, counted again from the truth.
    count_cut() { awk -F'\t' 'NR == FNR {z[$1] = $2; next} z[$1] != z[$2] {n++} END {print n + 0}' "$1" <(sort -u "$tmp/needs.txt"); }
    cut=$(count_cut "$out.files")
    said=$(sed -n '1s/.*Restent \([0-9]*\) require.*/\1/p' "$out$n")
    [[ $cut -eq $said ]] || fail "--zones $n says $said links, the truth is $cut" "$out$n"
    # Without the command: the sorted list, cut into parts with as many lines each.
    (cd "$game" && find src -name '*.luau' | sort | xargs wc -l) | awk -v n="$n" '$2 != "total" {f[++k] = $2; size[k] = $1; all += $1} END {for (i = 1; i <= k; i++) {print f[i] "\t" int(sum * n / all) + 1; sum += size[i]}}' >"$out.plain"
    order=$(count_cut "$out.plain")
    [[ $cut -lt $order ]] || fail "--zones $n is not better than the alphabet: $cut and $order"
    awk -F'\t' -v z="$(cut -f2 "$out.files" | sort -n | uniq -c | awk '{printf "%s ", $1}')" -v n="$n" -v a="$cut" -v b="$order" -v t="$(sort -u "$tmp/needs.txt" | wc -l)" 'BEGIN {print "zones: " n " groups, no file in two of them; " a " of " t " require between groups (" b " for the alphabet cut into equal parts); scripts: " z}'
    ask "$out" --zones "$n"
    [[ $(wc -m <"$out") -le 8000 ]] || fail "--zones $n is too long"
    has "$out" 'Core/DataService.luau (zone'
    has "$out" 'Événements choisis par calcul, qui peuvent toucher toute zone : src/ReplicatedStorage/Shared/Net.luau:5'
  done
}

# ---- Other languages ----
languages() {
  local out="$tmp/blood"
  cp -r "$game" "$tmp/Exact"
  "$studio" convert "$tmp/Exact" >/dev/null
  "$studio" context "$tmp/Exact" ShopServer >"$out"
  has "$out" 'ShopServer.server.blood — serveur'
  has "$out" 'demande : src/ServerScriptService/Shop/ShopService.blood'
  has "$out" 'Shop/ShopController.client.blood:'
  "$studio" new "$tmp/Seed" >/dev/null
  "$studio" context "$tmp/Seed" Main >"$out"
  has "$out" 'demande : code/shared/Rules.blood l.'
  has "$out" "collect(coin, hit) $(grep -n 'fn collect' "$tmp/Seed/code/server/Main.blood" | cut -d: -f1)-"
  local bad code
  for bad in "" "--zones 0" "--zones x" "--map Shop" "--wrong" "--who"; do
    code=0; "$studio" context "$game" $bad >"$out" || code=$?
    [[ $code -eq 2 ]] || fail "context $bad: exit status $code" "$out"
  done
  mkdir "$tmp/Empty"; code=0; "$studio" context "$tmp/Empty" Shop >"$out" || code=$?
  [[ $code -eq 2 ]] || fail "an empty folder: exit status $code" "$out"
  ask "$out" zzzzz; has "$out" 'Rien ne correspond'
  echo "languages: Luau, exact Blood and the older Blood of code/"
}

# ---- What an agent reads for ten tasks ----
# Without: one search for the word (8000 characters at most), then the whole files
# that the task needs. With: the answer, then only the lines of the functions to
# change. `files` comes from the generator, and every one must be in the answer.
R=src/ReplicatedStorage V=src/ServerScriptService C=src/StarterPlayer/StarterPlayerScripts
lines_of() { # ANSWER FILE@FUNCTION: characters of that function
  local file="${2%@*}" name="${2#*@}" span
  span="$(grep -oE "(^|[ .:])$name\([^)]*\) [0-9]+(-[0-9]+)?" "$1" | head -1 | grep -oE '[0-9]+(-[0-9]+)?$' || true)"
  if [[ -z $span ]]; then # only `file:line` is given: ten lines around it
    span="$(grep -oF "$file:" -m1 "$1" >/dev/null && grep -oE "${file//./\\.}:[0-9]+" "$1" | head -1 | grep -oE '[0-9]+$' || true)"
    [[ -n $span ]] || { wc -m <"$game/$file"; return; }
    span="$((span > 10 ? span - 10 : 1))-$((span + 10))"
  else
    sed -n "${span%-*}p" "$game/$file" | grep -qE "function( .*$name)?\(" || { echo "FAILED: $name is not at line $span of $file" >&2; return 1; }
    sed -n "${span#*-}p" "$game/$file" | grep -qE '\bend$' || { echo "FAILED: $name does not end at line $span of $file" >&2; return 1; }
  fi
  sed -n "${span%-*},${span#*-}p" "$game/$file" | wc -m
}
task() { # NAME | WORD | ANSWER ARGUMENTS | FILES | FILE@FUNCTION…
  local name="$1" word="$2" args="$3" files="$4" parts="$5" out="$tmp/task" search without with read=0 f p
  if [[ $args == *" "* && $args != --* ]]; then ask "$out" "$args"; else ask "$out" $args; fi
  search=$(set +o pipefail; grep -rn -- "$word" "$game/src" | sed "s|$game/||" | head -c 8000 | wc -m)
  [[ $word == . ]] && search=$( (cd "$game" && find src -name '*.luau') | wc -m)
  without=$search
  for f in $files; do
    without=$((without + $(wc -m <"$game/$f")))
    grep -qF "$f" "$out" || fail "$name: $f is not in the answer" "$out"
  done
  with=$(wc -m <"$out")
  [[ $with -le 8000 ]] || fail "$name: $with characters"
  for p in $parts; do read=$((read + $(lines_of "$out" "$p"))); done
  printf '%s\t%s\t%s\t%s\t%s\n' "$name" "$without" "$with" "$read" "$((with + read))" >>"$tmp/tasks"
}
tasks() {
  : >"$tmp/tasks"
  task "Baisser un prix de la boutique" ShopRules "boutique prix" "$R/Shop/ShopConfig.luau $R/Shop/ShopRules.luau $V/Shop/ShopService.luau" "$R/Shop/ShopRules.luau@costShop"
  task "Ajouter un argument à ShopRequest" ShopRequest ShopRequest "$C/Shop/ShopController.client.luau $V/Shop/ShopServer.server.luau" "$C/Shop/ShopController.client.luau@pressShop $V/Shop/ShopServer.server.luau@listen"
  task "Même chose, événement écrit entre guillemets" PetsRequest PetsRequest "$C/Pets/PetsController.client.luau $V/Pets/PetsServer.server.luau $R/Shared/Net.luau" "$C/Pets/PetsController.client.luau@pressPets $R/Shared/Net.luau@send"
  task "Changer l'affichage des pièces" Coins "--who Coins" "$V/Core/Leaderstats.server.luau $C/Core/Hud.client.luau $V/Combat/CombatService.luau" "$C/Core/Hud.client.luau@changed"
  task "Protéger la sauvegarde" DataService DataService "$V/Core/DataService.luau" "$V/Core/DataService.luau@save $V/Core/DataService.luau@load"
  task "Ouvrir les portes autrement" ShopCount "--who ShopCount" "src/Workspace/Doors/Door1.server.luau $V/Shop/ShopService.luau" "src/Workspace/Doors/Door1.server.luau@touched"
  task "Animer l'écran des quêtes" QuestsView QuestsView "$C/Quests/QuestsView.luau $C/Quests/QuestsController.client.luau" "$C/Quests/QuestsView.luau@showQuests"
  task "Limiter une commande de modérateur" TradeAdmin TradeAdmin "$V/Trade/TradeAdmin.luau $V/Trade/TradeService.luau" "$V/Trade/TradeAdmin.luau@TradeAdmin $V/Trade/TradeService.luau@doTrade"
  task "Changer un tout petit script" Loader Loader "$V/Core/Loader.server.luau" "$V/Core/Loader.server.luau@whole"
  task "Découvrir le jeu" . --map "" ""
  awk -F'\t' '
    BEGIN {print "tasks: characters read by an agent\n  without | answer + lines = with | ratio | task"}
    {w += $2; c += $5; r = $2 / $5; if (r < 1) worse++; ratio[NR] = r; printf "  %7d | %5d + %5d = %5d | %4.1f | %s\n", $2, $3, $4, $5, r, $1}
    END {for (i = 1; i <= NR; i++) for (j = i + 1; j <= NR; j++) if (ratio[j] < ratio[i]) {t = ratio[i]; ratio[i] = ratio[j]; ratio[j] = t}
      printf "  %7d | with %d | %.1f times less in total, median %.1f, %d of %d tasks read more with the command\n", w, c, w / c, (ratio[5] + ratio[6]) / 2, worse, NR}' "$tmp/tasks"
}

# Independent parts, side by side.
parts=()
for part in links events zones languages tasks; do ($part) >"$tmp/$part.log" 2>&1 & parts+=("$!"); done
code=0
i=0
for part in links events zones languages tasks; do wait "${parts[$i]}" || code=1; cat "$tmp/$part.log"; i=$((i + 1)); done
[[ $code -eq 0 ]] || { echo "studio context FAILED" >&2; exit 1; }
echo "studio context passed in $SECONDS s"
