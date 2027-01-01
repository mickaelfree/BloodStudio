#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The Play button runs a whole existing game: first the process and its protocol
# (docs/PLAY.md), then the window under a test display. The games are invented,
# nothing is online. With an argument, the pictures of the window go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
out="${1:-}"
[[ -x "$build/BloodStudio" && -x "$build/studio" && -x "$build/bloodstudio-luau" ]] || { echo "Run make game-tools native first" >&2; exit 2; }
lune="$build/tools/lune"
[[ -x "$lune" ]] || bash "$root/tools/install-rojo-lune.sh" "$build/tools" >/dev/null
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
tmp="$(mktemp -d)"
# A stopped program may still close its files: try the removal again.
trap 'for _ in 1 2 3 4 5; do rm -rf "$tmp" 2>/dev/null && break; sleep 0.2; done' EXIT

cat >"$tmp/seed.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local Instance, Vector3, CFrame, Color3 = roblox.Instance, roblox.Vector3, roblox.CFrame, roblox.Color3
local game = Instance.new("DataModel")
local world, server = game:GetService("Workspace"), game:GetService("ServerScriptService")
local function part(class, name, at, size, color)
	local p = Instance.new(class)
	p.Name, p.Anchored, p.CFrame, p.Size, p.Color, p.CanCollide, p.Transparency = name, true, at, size, color, true, 0
	p.Parent = world
	return p
end
local function code(name, text)
	local s = Instance.new("Script")
	s.Name, s.Source, s.Parent = name, text, server
end
local green, red = Color3.fromRGB(80, 140, 90), Color3.fromRGB(200, 60, 50)
part("SpawnLocation", "Start", CFrame.new(0, 0.5, 40), Vector3.new(12, 1, 12), green)
if process.args[1] == "big" then
	for i = 0, 16998 do part("Part", "Block" .. i, CFrame.new((i % 130) * 4 - 260, -0.5, i // 130 * 4 - 260), Vector3.new(4, 1, 4), Color3.fromRGB(i % 256, i // 130 % 256, 90)) end
	for i = 0, 299 do
		code("Job" .. i, `local part, n = workspace:WaitForChild("Block{i}"), 0\nwhile true do\n\ttask.wait()\n\tn += 1\n\tpart.Position += Vector3.new(0, n % 40 < 20 and 0.1 or -0.1, 0)\nend\n`)
	end
else
	part("Part", "Ground", CFrame.new(0, -0.5, 0), Vector3.new(120, 1, 120), green)
	part("Part", "Pad", CFrame.new(0, 0.2, 30), Vector3.new(6, 0.4, 4), red)
	part("Part", "Lift", CFrame.new(-10, 1, 20), Vector3.new(4, 1, 4), red)
	part("Part", "Tilted", CFrame.new(10, 2, 20) * CFrame.Angles(0, 0.5, 0.25), Vector3.new(4, 1, 4), red)
	part("Part", "Ghost", CFrame.new(20, 2, 20), Vector3.new(4, 4, 4), red)
	part("Part", "Gone", CFrame.new(24, 2, 20), Vector3.new(4, 4, 4), red)
end
fs.writeFile(process.args[2], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/seed.luau" small "$tmp/small.rbxl"
"$lune" run "$tmp/seed.luau" big "$tmp/big.rbxl"
"$build/studio" import "$tmp/small.rbxl" "$tmp/Small" >/dev/null
"$build/studio" import "$tmp/big.rbxl" "$tmp/Big" >/dev/null
code="$tmp/Small/src/ServerScriptService"
mkdir -p "$code"
cat >"$code/Main.server.luau" <<'LUAU'
local pad = workspace:WaitForChild("Pad")
print("ready")
pad.Touched:Connect(function(hit)
	local body = hit.Parent
	if not body:FindFirstChildOfClass("Humanoid") then return end
	workspace.Ghost.Transparency = 1
	workspace.Ghost.CanCollide = false
	workspace.Gone:Destroy()
	workspace.Lift.Position = Vector3.new(-10, 9, 20)
	local new = Instance.new("Part")
	new.Name, new.Anchored, new.Size, new.Position, new.Color = "New", true, Vector3.new(3, 3, 3), Vector3.new(0, 1.5, -20), Color3.fromRGB(40, 90, 220)
	new.Parent = workspace
	body:PivotTo(CFrame.new(30, 3, 30))
	warn("moved")
end)
pad.TouchEnded:Connect(function() print("left") end)
local click, prompt = Instance.new("ClickDetector"), Instance.new("ProximityPrompt")
click.Parent, prompt.Parent = workspace.Tilted, workspace.Start
click.MouseClick:Connect(function(player) print("click " .. player.Name) end)
prompt.Triggered:Connect(function(player) player.Character.Humanoid.WalkSpeed = 40 end)
game.Players.PlayerAdded:Connect(function(player)
	print("hello " .. player.Name)
	local screen, button = Instance.new("ScreenGui"), Instance.new("TextButton")
	button.Name, button.Text, button.Position, button.Size = "Shop", "Shop", UDim2.fromOffset(20, 20), UDim2.fromOffset(160, 50)
	button.Activated:Connect(function() button.Text = "Open" print("shop open") end)
	button.Parent, screen.Parent = screen, player:WaitForChild("PlayerGui")
end)
local Players = game:GetService("Players")
print("user " .. Players:GetUserIdFromNameAsync(Players:GetNameFromUserIdAsync(1234)))
print("sort", Enum.SortOrder.Name == Enum.SortOrder.Name, Enum.SortOrder.Name, Enum.SortOrder.Name.Name, Enum.SortOrder, Enum.SortOrder.Name.EnumType == Enum.SortOrder)
print("nobody " .. tostring(pcall(Players.GetUserIdFromNameAsync, Players, "Nobody")))
LUAU
printf 'task.wait(0.1)\nlocal none = nil\nprint(none.x)\n' >"$code/Bad.server.luau"
printf 'local x = = 1\n' >"$code/Unread.server.luau"
{ for n in $(seq 200); do echo "-- line $n"; done; printf 'workspace:WaitForChild("Pad").Touched:Wait()\ntask.wait(0.3)\nerror("odd")\n'; for n in $(seq 200); do echo "-- line $n"; done; } >"$code/Odd.server.luau"
cat >"$code/Belt.server.luau" <<'LUAU'
local lift = workspace:WaitForChild("Lift")
lift.Anchored = true
lift.Velocity = Vector3.new(0, 0, 8)
-- The pad drops the player here with no key held: only the belt leads to the end.
local function add(name, z, size)
	local part = Instance.new("Part")
	part.Name, part.Anchored, part.Size, part.Position = name, true, size, Vector3.new(30, 0.1, z)
	part.Parent = workspace
	return part
end
add("Belt", 22, Vector3.new(6, 0.2, 24)).AssemblyLinearVelocity = Vector3.new(0, 0, -12)
local done = false
add("End", 14, Vector3.new(6, 0.4, 1)).Touched:Connect(function()
	if not done then done = true print("carried") end
end)
LUAU
"$build/studio" convert "$code/Bad.server.luau" >"$tmp/Late.blood"
mv "$tmp/Late.blood" "$code/Late.server.blood"
(cd "$tmp/Small" && find . -type f -exec sha256sum {} + | sort) >"$tmp/before"

program() { STUDIO_PLAY_PROGRAM="$2" "$build/studio" play "$1"; }
live() { # PROGRAM ORDERS
  { printf 'program %s\n' "$(stat -c %s "$1")"; cat "$1" "$2"; } | "$build/bloodstudio-luau" --live --game
}
has() { grep -qP -- "$2" "$1" || { echo "missing: $2" >&2; cut -c1-300 "$1" | head -60 >&2; exit 1; }; }

# The protocol, twice with the same bytes.
program "$tmp/Small" "$tmp/small.luau"
printf 'screen\t1280\t720\njoin\tJoueur\t0\t5\t0\nstep\t0.05\n' >"$tmp/orders"
live "$tmp/small.luau" "$tmp/orders" >"$tmp/first"
id() { awk -F'\t' -v x="$1" -v z="$2" '$1 == "part" && $3 == x && $5 == z { print $2; exit }' "$tmp/first"; }
pad="$(id 0 30)" ghost="$(id 20 20)" gone="$(id 24 20)" lift="$(id -10 20)" tilted="$(id 10 20)"
{
  cat "$tmp/orders"
  printf 'click\tJoueur\t%s\nkey\tJoueur\tE\tdown\nkey\tJoueur\tE\tup\nstep\t0.05\n' "$tilted"
  printf 'at\tJoueur\t0\t3\t32\nstep\t0.05\nstep\t0.05\n'
  printf 'touch\tJoueur\t%s\nleave\tJoueur\t%s\nstep\t0.05\nstep\t0.05\n' "$pad" "$pad"
  printf 'at\tJoueur\t0\t-900\t0\nkey\tJoueur\tW\tdown\nstep\t0.05\nstep\t6\nleave\tJoueur\nstep\t0.05\n'
} >"$tmp/more"
live "$tmp/small.luau" "$tmp/more" >"$tmp/a"
live "$tmp/small.luau" "$tmp/more" >"$tmp/b"
cmp "$tmp/a" "$tmp/b"
test "$(grep -c '^\.$' "$tmp/a")" -eq 9
has "$tmp/a" '^at\tJoueur\t0\t4\t40$'
has "$tmp/a" '^walk\tJoueur\t16\t53\t1$'
has "$tmp/a" '^walk\tJoueur\t40\t53\t1$'
has "$tmp/a" '^walk\tJoueur\t[\d.]+\t53\t0$'
has "$tmp/a" '^log\tinfo\t.*click Joueur$'
has "$tmp/a" '^log\tinfo\tsrc/ServerScriptService/Main.server.luau:2: ready$'
has "$tmp/a" '^log\tinfo\t.*hello Joueur$'
has "$tmp/a" '^log\tinfo\t.*: user 1234$'
has "$tmp/a" '^log\tinfo\t.*: nobody false'
has "$tmp/a" '^log\tinfo\t.*: sort true Enum.SortOrder.Name Name SortOrder true$'
has "$tmp/a" '^gui\t1\d{9}\t.*\tShop(\t|$)'
has "$tmp/a" '^log\twarn\tsrc/ServerScriptService/Main.server.luau:14: moved$'
has "$tmp/a" '^log\tinfo\t.*: left$'
has "$tmp/a" '^log\terror\tsrc/ServerScriptService/Bad.server.luau:3: '
has "$tmp/a" '^log\terror\tsrc/ServerScriptService/Unread.server.luau:1: '
has "$tmp/a" '^log\terror\tsrc/ServerScriptService/Late.server.blood:\d+ \(ligne du Luau produit\): '
has "$tmp/a" "^gone\t$ghost\$"
has "$tmp/a" "^gone\t$gone\$"
has "$tmp/a" "^part\t$lift\t-10\t9\t20\t"
has "$tmp/a" "^part\t$lift\t-10\t9\t20\t.*\t0\t0\t8\t0\t0\t0\$" # it carries who stands on it
has "$tmp/a" '^part\t\d+\t0\t1.5\t-20\t3\t3\t3\t40\t90\t220\t0\t0\t1\t0\t0$'
has "$tmp/a" '^part\t\d+\t10\t2\t20\t4\t1\t4\t200\t60\t50\t28.64\d*\t0\t1\t0\t14.32\d*$'
has "$tmp/a" '^at\tJoueur\t30\t3\t30$'
test "$(grep -c '^at	Joueur	0	4	40$' "$tmp/a")" -eq 2 # it fell, then came back to the start

# A new game, from its files, then with a block of the window that is not saved.
"$build/studio" new "$tmp/Fresh" >/dev/null
printf 'join\tJoueur\t0\t5\t0\nstep\t0.05\n' >"$tmp/orders"
program "$tmp/Fresh" "$tmp/fresh.luau"
live "$tmp/fresh.luau" "$tmp/orders" >"$tmp/a"
test "$(grep -c '^part' "$tmp/a")" -gt 5
has "$tmp/a" '^at\tJoueur\t'
echo '__part(1,"Arena","Ground","SpawnLocation",5,0,7,20,1,10,10,20,30,90)' >"$tmp/parts"
STUDIO_PLAY_PARTS="$tmp/parts" program "$tmp/Fresh" "$tmp/fresh.luau"
live "$tmp/fresh.luau" "$tmp/orders" >"$tmp/a"
has "$tmp/a" '^part\t\d+\t5\t0\t7\t20\t1\t10\t10\t20\t30\t90\t0\t1\t0\t0$'
has "$tmp/a" '^at\tJoueur\t5\t3.5\t7$'

# A loop whose turns are long stops the play and names the script. One with short
# turns is stopped alone: studio/sim/faithful_tests.blood.
cp -r "$tmp/Small" "$tmp/Loop"
printf 'print("start")\ntask.wait(0.1)\nwhile true do string.rep("x", 1000000) end\n' >"$tmp/Loop/src/ServerScriptService/Loop.server.luau"
program "$tmp/Loop" "$tmp/loop.luau"
printf 'join\tJoueur\t0\t5\t0\nstep\t0.05\nstep\t1\nstep\t1\n' >"$tmp/orders"
live "$tmp/loop.luau" "$tmp/orders" >"$tmp/a" || ended=$?
test "${ended:-0}" = 3
has "$tmp/a" '^fail\tsrc/ServerScriptService/Loop.server.luau:3: .*too long'
test "$(tail -1 "$tmp/a")" = .

# 17,000 parts and 300 scripts: a step of 1/20 s, measured between two answers.
program "$tmp/Big" "$tmp/big.luau"
coproc GAME { "$build/bloodstudio-luau" --live --game; }
{ printf 'program %s\n' "$(stat -c %s "$tmp/big.luau")"; cat "$tmp/big.luau"; printf 'join\tJoueur\t0\t5\t0\nstep\t0.05\n'; } >&"${GAME[1]}"
answer() { count=0; while IFS= read -r line <&"${GAME[0]}" && [[ "$line" != . ]]; do count=$((count + 1)); done; }
answer
test "$count" -gt 17000
moved=0
times=()
for _ in $(seq 100); do
  from="${EPOCHREALTIME/[.,]/}"
  printf 'step\t0.05\n' >&"${GAME[1]}"
  answer
  moved=$((moved + count))
  times+=($((${EPOCHREALTIME/[.,]/} - from)))
done
middle="$(printf '%s\n' "${times[@]}" | sort -n | sed -n 95p)"
test "$moved" -gt 28000 # close to 300 parts at each step
echo "17000 parts, 300 scripts, $((moved / 100)) lines a step: 95 steps of 100 under $middle us"
test "$middle" -lt 25000
exec {GAME[1]}>&-
wait "$GAME_PID"
echo "Play protocol test passed"
test "${out:-}" != --protocol || exit 0

# The window, on the same games. Each one is private to its own display.
export GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory
play() { # KIND GAME
  mkdir -p "$tmp/$1.home" "$tmp/$1.shots"
  HOME="$tmp/$1.home" XDG_RUNTIME_DIR="$tmp/$1.home" TMPDIR="$tmp/$1.home" BLOODSTUDIO_TEST_PLAY="$1" timeout 60 \
    "$build/test-display" "$build/BloodStudio" --game-test "$tmp/$1.shots" "$2/studio.game" >"$tmp/$1.log" 2>&1 &&
    grep -q "Play OK" "$tmp/$1.log" || { echo "FAIL window $1" >&2; cat "$tmp/$1.log" >&2; return 1; }
  grep "longest pause" "$tmp/$1.log" || true
  # No program or edited block stays behind.
  test -z "$(find "$tmp/$1.home" -name 'bloodstudio-play-*')"
}
jobs=()
play small "$tmp/Small" & jobs+=($!)
play big "$tmp/Big" & jobs+=($!)
play loop "$tmp/Loop" & jobs+=($!)
bad=0
for job in "${jobs[@]}"; do wait "$job" || bad=1; done
if [[ -n "$out" ]]; then
  mkdir -p "$out"
  for kind in small big loop; do for shot in "$tmp/$kind.shots"/*.png; do [[ ! -e "$shot" ]] || cp "$shot" "$out/$kind-$(basename "$shot")"; done; done
fi
test "$bad" -eq 0
# Playing wrote nothing in the project, except the build that opening makes.
(cd "$tmp/Small" && find . -type f -not -path './build/*' -exec sha256sum {} + | sort) | cmp - "$tmp/before"
echo "Play window test passed"
