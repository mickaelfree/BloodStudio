#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# An existing Roblox game opened in Blood Studio: change it, undo, edit a
# script, receive versions, send a draft and publish. The studio command is a
# stand-in that follows docs/ROBLOX.md. Everything is local, nothing is sent.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
out="${1:-}"
[[ -x "$build/BloodStudio" ]] || { echo "Run make native first" >&2; exit 2; }
lune="$build/tools/lune"
[[ -x "$lune" ]] || bash "$root/tools/install-rojo-lune.sh" "$build/tools" >/dev/null
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export HOME="$tmp" XDG_RUNTIME_DIR="$tmp"
unset ROBLOX_API_KEY

# Writes the original game, then answers as studio: base + src + changes.
cat >"$tmp/studio.luau" <<'LUAU'
local fs, process, serde = require("@lune/fs"), require("@lune/process"), require("@lune/serde")
local roblox = require("@lune/roblox")
local verb, root, a, b = process.args[1], process.args[2], process.args[3], process.args[4]
local Instance, Vector3, CFrame, Color3 = roblox.Instance, roblox.Vector3, roblox.CFrame, roblox.Color3
local base = root .. "/base/Place.rbxl"

local function answer(value, code)
	-- Lua cannot tell an empty list from an empty object.
	for name, item in value do if type(item) == "table" and #item == 0 then value[name] = nil end end
	print(serde.encode("json", value))
	process.exit(code or 0)
end

local function part(name, parent, position, size, color)
	local p = Instance.new("Part")
	p.Name, p.Anchored, p.Size, p.Color, p.CFrame, p.Transparency = name, true, size, color, position, 0
	p.Parent = parent
	return p
end

local function original()
	local game = Instance.new("DataModel")
	local world = game:GetService("Workspace")
	local map = Instance.new("Folder")
	map.Name, map.Parent = "My Map", world
	part("Ground", map, CFrame.new(0, -0.5, 0), Vector3.new(40, 1, 40), Color3.fromRGB(80, 140, 90))
	part("Door", map, CFrame.new(-6, 3, -4), Vector3.new(4, 6, 1), Color3.fromRGB(90, 90, 200))
	part("Door", map, CFrame.new(4.5, 3, -4) * CFrame.Angles(0, 0.5, 0), Vector3.new(4, 6, 1), Color3.fromRGB(200, 160, 90)).Name = "Door"
	part("Lamp", map, CFrame.new(0, 7, 2), Vector3.new(2, 2, 2), Color3.fromRGB(250, 240, 160))
	local s = Instance.new("Script")
	s.Name, s.Source, s.Parent = "Main", "-- Épreuve\r\nprint(\"start\")\r\n", game:GetService("ServerScriptService")
	return game
end

local function save(game, path) fs.writeFile(path, roblox.serializePlace(game)) end

if verb == "seed" then
	fs.writeFile(base, "")
	save(original(), base)
	fs.writeFile(root .. "/src/ServerScriptService/Main.server.luau", original().ServerScriptService.Main.Source)
	return
end

local function manifest(version)
	fs.writeFile(root .. "/studio.game", `name Village\nplace 123456\nversion {version}\n`)
end

-- Same words as studio/project: quotes, then \" and \\ inside them.
local function word(line)
	line = line:match("^%s*(.*)$")
	if line:sub(1, 1) ~= '"' then return line:match("^(%S*)%s*(.*)$") end
	local i, text = 2, ""
	while line:sub(i, i) ~= '"' do
		if line:sub(i, i) == "\\" then i += 1 end
		text ..= line:sub(i, i)
		i += 1
	end
	return text, line:sub(i + 1):match("^%s*(.*)$")
end
local function plain(name) return (name:gsub("%%(%x%x)", function(h) return string.char(tonumber(h, 16)) end)) end
local function find(game, path)
	local at = game
	for piece in path:gmatch("[^/]+") do
		local name, count = piece:match("^(.-)%[(%d+)%]$")
		local left, found = tonumber(count or 1), nil
		for _, child in at:GetChildren() do
			if child.Name == plain(name or piece) then
				left -= 1
				if left == 0 then found = child break end
			end
		end
		at = found or error(path .. " does not exist", 0)
	end
	return at
end

local function build()
	local game = roblox.deserializePlace(fs.readFile(base))
	local changes = {}
	local source = fs.readFile(root .. "/src/ServerScriptService/Main.server.luau")
	local main = game.ServerScriptService.Main
	if main.Source ~= source then
		main.Source = source
		table.insert(changes, "ServerScriptService/Main (Source)")
	end
	local file, number = root .. "/changes/editeur.edit", 0
	for line in (fs.isFile(file) and fs.readFile(file) or ""):gmatch("[^\n]*") do
		number += 1
		if line == "" or line:sub(1, 1) == "#" then continue end
		local ok, reason = pcall(function()
			local verb, rest = word(line)
			local path, rest = word(rest)
			local item = find(game, path)
			if verb == "remove" then item:Destroy() table.insert(changes, path .. " (removed)") return end
			if verb == "rename" then
				local name = plain((word(rest)))
				if name == "Refused" then error("this name is refused", 0) end
				item.Name = name
				table.insert(changes, path .. " (Name)")
				return
			end
			if verb ~= "set" then error("unknown command " .. verb, 0) end
			local property, value = rest:match("^(%S+) (.*)$")
			property = property:gsub(":.*", "")
			local n = {}
			for v in value:gmatch("%S+") do table.insert(n, tonumber(v) or 0) end
			if property == "CFrame" then assert(#n == 12) item.CFrame = CFrame.new(table.unpack(n))
			elseif property == "size" or property == "Size" then assert(#n == 3) item.Size = Vector3.new(table.unpack(n))
			elseif property == "Color3uint8" then item.Color = Color3.fromHex(value)
			elseif property == "Transparency" then item.Transparency = n[1]
			elseif property == "Material" then assert(n[1] == 288) item.Material = roblox.Enum.Material.Neon
			else error("no property " .. property, 0) end
			table.insert(changes, `{path} ({property})`)
		end)
		if not ok then answer({ ok = false, issues = { { path = "changes/editeur.edit", message = `line {number}: {reason}` } } }, 2) end
	end
	save(game, root .. "/build/Village.rbxl")
	return changes
end

-- The key must arrive in the environment, and only for these two commands.
local key = process.env.ROBLOX_API_KEY or "none"
local log = root .. "/../calls"
fs.writeFile(log, fs.readFile(log) .. `{table.concat(process.args, " ")} key={key}\n`)

if verb == "build" then answer({ ok = true, game = "Village", output = "build/Village.rbxl", changes = build(), issues = {} }) end
if verb == "sync" then build() answer({ ok = true, message = "", revision = "" }) end
if verb == "push" then
	local version = if a == "--live" then 19 else 18
	manifest(version)
	answer({ ok = true, version = version })
end
if verb == "pull" and key == "secret-conflict" then
	answer({ ok = false, error = "La version en ligne touche les mêmes objets.", conflicts = { "Workspace/My Map/Door" } }, 2)
end
if verb == "pull" then
	fs.copy(base, root .. "/../before-pull.rbxl", true)
	local game = roblox.deserializePlace(fs.readFile(base))
	part("Tower", game.Workspace["My Map"], CFrame.new(-10, 6, 8), Vector3.new(4, 12, 4), Color3.fromRGB(180, 90, 60))
	save(game, base)
	manifest(20)
	answer({ ok = true, version = 20 })
end
answer({ ok = false, error = "unknown command" }, 2)
LUAU

game="$tmp/Village"
mkdir -p "$tmp/bin" "$tmp/shots" "$game"/{base,build,changes,src/ServerScriptService}
cp "$build/BloodStudio" "$tmp/bin/BloodStudio"
printf '#!/bin/sh\nexec "%s" run "%s" "$@"\n' "$lune" "$tmp/studio.luau" >"$tmp/bin/studio"
chmod +x "$tmp/bin/studio"
printf 'name Village\nplace 123456\nversion 17\n' >"$game/studio.game"
: >"$tmp/calls"
"$tmp/bin/studio" seed "$game"
cp "$game/base/Place.rbxl" "$tmp/original.rbxl"

export GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory
export BLOODSTUDIO_SYNC_MS=300 BLOODSTUDIO_TEST_PROJECT="$game"
timeout 60 "$build/test-display" "$tmp/bin/BloodStudio" --project-test "$tmp/shots" "$game/studio.game" >"$tmp/log" 2>&1 &
window=$!
for _ in $(seq 300); do grep -q "code saved" "$tmp/log" && break; kill -0 "$window" 2>/dev/null || break; sleep 0.1; done
cp "$game/src/ServerScriptService/Main.server.luau" "$tmp/saved.luau"
printf -- '-- from Git\r\n' >>"$game/src/ServerScriptService/Main.server.luau"
status=0
wait "$window" || status=$?
if [[ -n "$out" ]]; then cp "$tmp"/shots/*.png "$out/" 2>/dev/null || true; fi
if [[ $status -ne 0 ]] || ! grep -q "Project OK" "$tmp/log"; then cat "$tmp/log" "$tmp/calls" "$game/changes/editeur.edit" >&2; exit 1; fi

fail() { echo "$1" >&2; cat "$tmp/log" "$tmp/calls" "$game/changes/editeur.edit" >&2; exit 1; }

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
diff "$tmp/expected.edit" "$game/changes/editeur.edit" >&2 || fail "wrong changes"
# The script keeps its Windows line ends.
diff <(printf -- '-- Épreuve\r\nprint("start")\r\nprint("été")\r\n') "$tmp/saved.luau" >&2 || fail "wrong script"
# Only the received version may change the original game.
cmp -s "$tmp/original.rbxl" "$tmp/before-pull.rbxl" || fail "the window wrote in base/"
# A key reaches only the command it was typed for, through its environment.
diff - <(grep -v 'key=none$' "$tmp/calls") >&2 <<CALLS || fail "wrong commands"
push $game key=secret-draft
push $game --live 123456 key=secret-live
pull $game 123456 key=secret-pull
pull $game key=secret-conflict
CALLS
if grep 'key=none$' "$tmp/calls" | grep -vxE "(build|sync) $game key=none" >&2; then fail "a command ran without its key"; fi
if grep -rlF secret- "$game" "$tmp/log" "$tmp/shots" >&2; then fail "a key was stored"; fi
for name in project-edited project-code project-push project-pull; do [[ -s "$tmp/shots/$name.png" ]] || fail "missing $name.png"; done
echo "Blood Studio Roblox test passed"
