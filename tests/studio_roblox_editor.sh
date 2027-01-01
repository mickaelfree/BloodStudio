#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# An existing Roblox game opened in Blood Studio: change it, undo, edit a
# script, receive versions, send a draft and publish. The studio command is the
# real one, connected to the fake Roblox of tests/cloud on 127.0.0.1. With an
# argument, the pictures of the window are copied to that folder.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
out="${1:-}"
[[ -x "$build/BloodStudio" && -x "$build/studio" ]] || { echo "Run make game-tools native first" >&2; exit 2; }
lune="$build/tools/lune"
[[ -x "$lune" ]] || bash "$root/tools/install-rojo-lune.sh" "$build/tools" >/dev/null
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
tmp="$(mktemp -d)"
trap 'kill "${server:-}" 2>/dev/null || true; rm -rf "$tmp"' EXIT
export HOME="$tmp" XDG_RUNTIME_DIR="$tmp"
unset ROBLOX_API_KEY

# The work of the other people: the first game, a tower, then another script.
cat >"$tmp/others.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local verb, file = process.args[1], process.args[2]
local Instance, Vector3, CFrame, Color3 = roblox.Instance, roblox.Vector3, roblox.CFrame, roblox.Color3
local function part(name, parent, position, size, color)
	local p = Instance.new("Part")
	p.Name, p.Anchored, p.Size, p.Color, p.CFrame, p.Transparency = name, true, size, color, position, 0
	p.Material = roblox.Enum.Material.Wood
	p.Parent = parent
end
local game
if verb == "seed" then
	game = Instance.new("DataModel")
	local map = Instance.new("Folder")
	map.Name, map.Parent = "My Map", game:GetService("Workspace")
	part("Ground", map, CFrame.new(0, -0.5, 0), Vector3.new(40, 1, 40), Color3.fromRGB(80, 140, 90))
	part("Door", map, CFrame.new(-6, 3, -4), Vector3.new(4, 6, 1), Color3.fromRGB(90, 90, 200))
	part("Door", map, CFrame.new(4.5, 3, -4) * CFrame.Angles(0, 0.5, 0), Vector3.new(4, 6, 1), Color3.fromRGB(200, 160, 90))
	part("Lamp", map, CFrame.new(0, 7, 2), Vector3.new(2, 2, 2), Color3.fromRGB(250, 240, 160))
	local s = Instance.new("Script")
	s.Name, s.Source, s.Parent = "Main", "-- Épreuve\r\nprint(\"start\")\r\n", game:GetService("ServerScriptService")
else
	game = roblox.deserializePlace(fs.readFile(file))
	if verb == "tower" then
		part("Tower", game.Workspace["My Map"], CFrame.new(-10, 6, 8), Vector3.new(4, 12, 4), Color3.fromRGB(180, 90, 60))
	elseif verb == "script" then
		game.ServerScriptService.Main.Source ..= "-- theirs\r\n"
	elseif verb == "check" then
		local map = game.Workspace["My Map"]
		local door = map["Big Door"]
		assert(map.Door.Size == Vector3.new(4, 6, 1), "the other door changed")
		assert(door.Size == Vector3.new(3, 6, 1) and door.CFrame.Position == Vector3.new(6.25, 3, -4), "size or position")
		assert(door.Color:ToHex():lower() == "f0565b" and door.Transparency == 0.5, "color or transparency")
		assert(door.Material == roblox.Enum.Material.Neon, "material")
		assert(map.Lamp and game.ServerScriptService.Main.Source:find("été"), "lamp or script")
		return
	end
end
fs.writeFile(process.args[3] or file, roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/others.luau" seed "$tmp/online.rbxl"
"$lune" run "$root/tests/cloud/server.luau" "$tmp/online.rbxl" 0 >"$tmp/server" 2>&1 &
server=$!
for _ in $(seq 100); do grep -q http "$tmp/server" && break; sleep 0.05; done
STUDIO_ROBLOX_URL="$(head -1 "$tmp/server")"
[[ "$STUDIO_ROBLOX_URL" == http://127.0.0.1:* ]] || { cat "$tmp/server" >&2; exit 1; }
export STUDIO_ROBLOX_URL
publish() { curl -q -sS --fail --noproxy '*' --data-binary "@$1" "$STUDIO_ROBLOX_URL/_test/edit?published=true" >/dev/null; }
for _ in $(seq 16); do publish "$tmp/online.rbxl"; done # version 17

# Writes what the window asked, plays the other people, then runs studio.
game="$tmp/Village"
mkdir "$tmp/bin" "$tmp/shots"
cp "$build/BloodStudio" "$tmp/bin/BloodStudio"
cat >"$tmp/bin/studio" <<SH
#!/bin/bash
set -eu
cd "$tmp"
echo "\$* key=\${ROBLOX_API_KEY:-none}" >>calls
$(declare -f publish)
others() { "$lune" run others.luau "\$1" online.rbxl theirs.rbxl; publish theirs.rbxl; }
case "\$1 \${ROBLOX_API_KEY:-none}" in
  build*) if grep -qs Refused Village/changes/editeur.edit; then
      echo '{"ok":false,"issues":[{"path":"changes/editeur.edit","message":"refused by the test"}]}'; exit 2; fi ;;
  *secret-draft) cp Village/changes/editeur.edit sent.edit; cmp Village/base/Place.rbxl original.rbxl && touch base-kept; sleep 0.4 ;;
  *secret-pull) others tower ;;
  *secret-conflict) printf -- '-- mine\r\n' >>Village/src/ServerScriptService/Main.server.luau; others script ;;
esac
[[ -z "\${ROBLOX_API_KEY:-}" ]] || export ROBLOX_API_KEY=fake-key
exec "$build/studio" "\$@"
SH
chmod +x "$tmp/bin/studio"
ROBLOX_API_KEY=fake-key "$build/studio" pull "$game" 123456 >"$tmp/log" || { cat "$tmp/log" >&2; exit 1; }
cp "$game/base/Place.rbxl" "$tmp/original.rbxl"
script="$game/src/ServerScriptService/Main.server.luau"
# The game is in Git, with an address online: every saved change must reach it.
export GIT_AUTHOR_NAME=Test GIT_AUTHOR_EMAIL=test@example.invalid GIT_COMMITTER_NAME=Test GIT_COMMITTER_EMAIL=test@example.invalid
git init -q --bare "$tmp/online.git"
git -C "$game" init -q -b game
git -C "$game" add -A
git -C "$game" commit -qm start
git -C "$game" remote add origin "$tmp/online.git"
git -C "$game" push -qu origin game

export GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory
export BLOODSTUDIO_SYNC_MS=300 BLOODSTUDIO_TEST_PROJECT="$game"
timeout 60 "$build/test-display" "$tmp/bin/BloodStudio" --project-test "$tmp/shots" "$game/studio.game" >"$tmp/log" 2>&1 &
window=$!
for _ in $(seq 300); do grep -q "code saved" "$tmp/log" && break; kill -0 "$window" 2>/dev/null || break; sleep 0.1; done
cp "$script" "$tmp/saved.luau"
printf -- '-- from Git\r\n' >>"$script"
status=0
wait "$window" || status=$?
if [[ -n "$out" ]]; then cp "$tmp"/shots/*.png "$out/" 2>/dev/null || true; fi
fail() { echo "$1" >&2; cat "$tmp/log" "$tmp/calls" "$tmp/sent.edit" >&2; exit 1; }
[[ $status -eq 0 ]] && grep -q "Project OK" "$tmp/log" || fail "the window stopped"

# One line per property, in the order of the changes. The refused name and the
# removal were undone.
door='"Workspace/My Map/Door[2]"'
cat >"$tmp/expected.edit" <<EDIT
# Écrit par la fenêtre Blood Studio. Format : docs/ROBLOX.md
set $door Color3uint8 #F0565B
set $door Transparency 0.5
set $door Material 288
set $door CFrame 6.25 3.0 -4.0 0.87757874 0.0 0.47943115 0.0 1.0 0.0 -0.47943115 0.0 0.87757874
set $door size 3.0 6.0 1.0
rename $door "Big Door"
EDIT
diff "$tmp/expected.edit" "$tmp/sent.edit" >&2 || fail "wrong changes"
[[ -e "$tmp/base-kept" ]] || fail "the window wrote in base/"
# The script keeps its Windows line ends.
diff <(printf -- '-- Épreuve\r\nprint("start")\r\nprint("été")\r\n') "$tmp/saved.luau" >&2 || fail "wrong script"
# Roblox received the changes, first as a draft, then for the players.
for n in 18 19; do "$lune" run "$tmp/others.luau" check "$tmp/online.rbxl.versions/123456-$n.rbxl" || fail "wrong version $n"; done
tr -d ' \n\t' <"$tmp/online.rbxl.versions/state.json" >"$tmp/state"
for want in 'false,"number":18|"number":18,"published":false' 'true,"number":19|"number":19,"published":true'; do
  grep -qE "$want" "$tmp/state" || fail "wrong state: $want"
done
# The refused download lost nothing.
grep -q -- '-- mine' "$script" || fail "local work lost"
# A key reaches only the command it was typed for, through its environment.
diff - <(grep -v 'key=none$' "$tmp/calls" | sed -E 's/--yes [0-9a-f]{12} /--yes REVISION /') >&2 <<CALLS || fail "wrong commands"
push $game key=secret-draft
push $game --yes REVISION key=secret-draft
push $game --live 123456 key=secret-live
push $game --live 123456 --yes REVISION key=secret-live
pull $game 123456 key=secret-pull
pull $game key=secret-conflict
CALLS
if grep 'key=none$' "$tmp/calls" | grep -vxE "(build|sync|share) $game( --yes [0-9a-f]{12})? key=none" >&2; then fail "unexpected command"; fi
# Someone who downloads the game from Git finds the saved work and the new base.
git clone -q -b game "$tmp/online.git" "$tmp/clone"
[[ "$(git -C "$tmp/clone" rev-list --count HEAD)" -ge 3 ]] || fail "the changes did not reach Git"
grep -q "été" "$tmp/clone/src/ServerScriptService/Main.server.luau" || fail "the script did not reach Git"
grep -q "^version 20$" "$tmp/clone/studio.game" || fail "the received version did not reach Git"
if git -C "$tmp/clone" log -p --all | grep -qaF secret-; then fail "a key reached Git"; fi
if grep -rlF secret- "$game" "$tmp/log" "$tmp/shots" >&2; then fail "a key was stored"; fi
for name in project-edited project-code project-push project-pull; do [[ -s "$tmp/shots/$name.png" ]] || fail "missing $name.png"; done

# The scripts of another invented game, in Blood and back, from the window.
town="$tmp/Town"
cat >"$tmp/town.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local game = roblox.Instance.new("DataModel")
local function add(class, name, parent, source)
	local s = roblox.Instance.new(class)
	s.Name, s.Source, s.Parent = name, source, parent
end
local shared, server, world = game:GetService("ReplicatedStorage"), game:GetService("ServerScriptService"), game:GetService("Workspace")
add("ModuleScript", "Prices", shared, "--!strict\n-- Prix de la ville\nlocal Prices = {}\n\nfunction Prices.of(name: string): number\n\treturn if name == \"Pain\" then 2 else 5\nend\n\nreturn Prices\n")
add("Script", "Main", server, 'local Players = game:GetService("Players")\r\n\r\n-- PlayerAdded\r\nlocal function onJoin(player)\r\n\tprint("Bonjour " .. player.Name)\r\nend\r\nPlayers.PlayerAdded:Connect(onJoin)\r\n')
add("Script", "Hello", world, 'print("un")\n')
add("Script", "Hello", world, 'print("deux")\n')
add("LocalScript", "Vue: 3D", world, 'print("vue")\n')
-- Not a program: Roblox keeps it, and so does the window.
add("ModuleScript", "Broken", shared, "-- brouillon\nlocal = 1\n")
fs.writeFile(process.args[1], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/town.luau" "$tmp/town.rbxl"
"$build/studio" import "$tmp/town.rbxl" "$town" >"$tmp/log" || fail "town not imported"
cp -r "$town/src" "$tmp/town-src"
: >"$tmp/calls"
status=0
BLOODSTUDIO_TEST_SCRIPTS=1 timeout 60 "$build/test-display" "$tmp/bin/BloodStudio" --project-test "$tmp/shots" "$town/studio.game" >"$tmp/log" 2>&1 || status=$?
if [[ -n "$out" ]]; then cp "$tmp"/shots/scripts-*.png "$out/" 2>/dev/null || true; fi
[[ $status -eq 0 ]] && grep -q "Scripts OK" "$tmp/log" || fail "the script tools stopped"
# Every script that nobody changed has its first text again, byte for byte.
cp "$town/src/ReplicatedStorage/Prices.luau" "$tmp/changed.luau"
grep -q 'été $ {1 + 1}' "$tmp/changed.luau" || fail "the change in Blood was lost"
cp "$tmp/town-src/ReplicatedStorage/Prices.luau" "$town/src/ReplicatedStorage/Prices.luau"
diff -r "$tmp/town-src" "$town/src" >&2 || fail "a script did not come back"
[[ -z "$(ls -A "$town/build/convert" 2>/dev/null)" ]] || fail "a working file was left"
if grep -v 'key=none$' "$tmp/calls" >&2; then fail "a script tool saw a key"; fi
echo "Blood Studio Roblox test passed"
