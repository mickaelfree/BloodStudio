#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# What the scripts of an invented game change beside the parts: highlights,
# particles, beams, trails, lights, sky, materials. First the lines of
# docs/PLAY.md, then the window. With an argument, the pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
out="${1:-}"
[[ -x "$build/studio" && -x "$build/bloodstudio-luau" ]] || { echo "Run make game-tools native first" >&2; exit 2; }
lune="$build/tools/lune"
[[ -x "$lune" ]] || bash "$root/tools/install-rojo-lune.sh" "$build/tools" >/dev/null
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/seed.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local Instance, Vector3, CFrame, Color3, Enum = roblox.Instance, roblox.Vector3, roblox.CFrame, roblox.Color3, roblox.Enum
local game = Instance.new("DataModel")
local world = game:GetService("Workspace")
local function new(class, props, parent)
	local i = Instance.new(class)
	for k, v in props do i[k] = v end
	i.Parent = parent
	return i
end
local function part(name, at, size, color, parent)
	return new("Part", { Name = name, Anchored = true, CFrame = CFrame.new(at), Size = size, Color = color, CanCollide = true, Transparency = 0 }, parent or world)
end
part("Ground", Vector3.new(0, -0.5, 0), Vector3.new(120, 1, 120), Color3.fromRGB(60, 60, 60))
new("SpawnLocation", { Name = "Start", Anchored = true, CFrame = CFrame.new(0, 0.5, 20), Size = Vector3.new(12, 1, 12), Transparency = 0, CanCollide = true, Color = Color3.fromRGB(60, 60, 60) }, world)
local chest = new("Model", { Name = "Chest" }, world)
part("Box", Vector3.new(-9, 2, 4), Vector3.new(4, 4, 4), Color3.fromRGB(70, 70, 70), chest)
part("Lid", Vector3.new(-9, 4.5, 4), Vector3.new(4, 1, 4), Color3.fromRGB(70, 70, 70), chest)
local lamp = part("Lamp", Vector3.new(9, 4, 4), Vector3.new(1, 1, 1), Color3.fromRGB(70, 70, 70))
new("PointLight", { Name = "Light", Enabled = true, Brightness = 1, Range = 10, Color = Color3.fromRGB(255, 255, 255) }, lamp)
local off = new("ParticleEmitter", { Name = "Off", Enabled = false, Rate = 7 }, lamp)
local store = game:GetService("ReplicatedStorage")
local spell = part("Spell", Vector3.new(0, 0, 0), Vector3.new(1, 1, 1), Color3.fromRGB(70, 70, 70), store)
spell.Transparency, spell.CanCollide = 1, false
local hook = new("Attachment", { Name = "Hook", CFrame = CFrame.new(0, 2, 0) }, spell)
new("ParticleEmitter", { Name = "Burst", Enabled = false, Rate = 5 }, hook)
new("Atmosphere", { Name = "Air", Density = 0.3 }, game:GetService("Lighting"))
game:GetService("Lighting").ClockTime = 9
fs.writeFile(process.args[1], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/seed.luau" "$tmp/fx.rbxl"
"$build/studio" import "$tmp/fx.rbxl" "$tmp/Effects" >/dev/null
code="$tmp/Effects/src/ServerScriptService"
mkdir -p "$code"
cat >"$code/Main.server.luau" <<'LUAU'
local store, tweens, lighting = game:GetService("ReplicatedStorage"), game:GetService("TweenService"), game:GetService("Lighting")
local chest, lamp = workspace.Chest, workspace.Lamp
local function on(key, act) workspace:SetAttribute(key, false) workspace:GetAttributeChangedSignal(key):Connect(act) end
local acts = {}
local glow
local lit = {}
function acts.Y()
	glow = Instance.new("Highlight")
	glow.FillColor, glow.FillTransparency, glow.OutlineColor = Color3.fromRGB(255, 0, 255), 0, Color3.fromRGB(255, 255, 0)
	glow.Parent = chest
end
function acts.X() glow.FillColor, glow.Adornee = Color3.fromRGB(0, 255, 255), lamp end
function acts.C() glow.Enabled = false end
function acts.V()
	glow.Enabled = true
	glow.Adornee = game.Players:GetPlayers()[1].Character
end
function acts.B() glow:Destroy() end
function acts.N()
	local spell = store.Spell:Clone()
	spell.Position = Vector3.new(0, 3, 4)
	spell.Parent = workspace
	local burst = spell.Hook.Burst
	burst.Color = ColorSequence.new(Color3.fromRGB(0, 255, 0))
	burst.Size, burst.Lifetime, burst.Speed = NumberSequence.new(3), NumberRange.new(2), NumberRange.new(0.5)
	burst.LightEmission, burst.SpreadAngle = 1, Vector2.new(180, 180)
	burst:Emit(30)
	game:GetService("Debris"):AddItem(spell, 3)
end
function acts.M()
	local one, two = Instance.new("Attachment"), Instance.new("Attachment")
	one.Position, two.Position = Vector3.new(0, 1, 0), Vector3.new(0, 1, 0)
	one.Parent, two.Parent = chest.Lid, lamp
	local beam = Instance.new("Beam")
	beam.Attachment0, beam.Attachment1, beam.Width0, beam.Width1, beam.FaceCamera = one, two, 1.5, 1.5, true
	beam.Color, beam.Transparency, beam.LightEmission = ColorSequence.new(Color3.fromRGB(0, 0, 255)), NumberSequence.new(0), 1
	beam.Parent = lamp
	lamp.Light.Color, lamp.Light.Range = Color3.fromRGB(255, 0, 0), 30
	tweens:Create(lamp.Light, TweenInfo.new(0.5), { Brightness = 8 }):Play()
	lamp.Off.Enabled = true
end
function acts.L()
	tweens:Create(chest.Box, TweenInfo.new(0.5), { Color = Color3.fromRGB(255, 120, 0), Size = Vector3.new(6, 8, 4), Transparency = 0.1 }):Play()
end
function acts.K() chest.Box.Material, chest.Box.Transparency = Enum.Material.Neon, 0 end
function acts.J()
	-- The smoke of G grows for five seconds: it would hide the chest and the trail that the window then counts.
	for _, old in lit do old:Destroy() end
	lit = {}
	lighting.ClockTime += 14
	lighting.Air.Density = 0
	lighting.Air.Name = "Mist"
end
function acts.F()
	local ball = Instance.new("Part")
	ball.Shape = Enum.PartType.Ball
	ball.Anchored, ball.Size, ball.Position = true, Vector3.new(1, 2, 1), Vector3.new(-14, 11, 4)
	local top, low = Instance.new("Attachment", ball), Instance.new("Attachment", ball)
	top.Position, low.Position = Vector3.new(0, 1, 0), Vector3.new(0, -1, 0)
	local trail = Instance.new("Trail")
	trail.Attachment0, trail.Attachment1, trail.Lifetime, trail.FaceCamera = top, low, 20, true
	trail.Color, trail.Transparency = ColorSequence.new(Color3.fromRGB(255, 255, 0)), NumberSequence.new(0)
	trail.Parent, ball.Parent = ball, workspace
	tweens:Create(ball, TweenInfo.new(1, Enum.EasingStyle.Linear), { Position = Vector3.new(14, 11, 4) }):Play()
	ball.Destroying:Connect(function() print("ball gone") end)
	task.delay(3, function() trail:Clear() task.wait(0.5) ball:Destroy() end)
end
function acts.H() lighting.Mist:Destroy() end
function acts.G()
	local body = game.Players:GetPlayers()[1].Character
	local fire = Instance.new("Fire")
	fire.Parent = body.Head
	lit = { fire }
	for _, class in { "Smoke", "Sparkles", "SpotLight" } do
		local one = Instance.new(class)
		one.Parent = body.HumanoidRootPart
		table.insert(lit, one)
	end
end
LUAU
cat >>"$code/Main.server.luau" <<'LUAU'
local remote = Instance.new("RemoteEvent")
remote.Name, remote.Parent = "Act", store
remote.OnServerEvent:Connect(function(_, key) acts[key]() print("did " .. key) end)
LUAU
mkdir -p "$tmp/Effects/src/StarterPlayer/StarterPlayerScripts"
cat >"$tmp/Effects/src/StarterPlayer/StarterPlayerScripts/Keys.client.luau" <<'LUAU'
local remote = game:GetService("ReplicatedStorage"):WaitForChild("Act")
game:GetService("UserInputService").InputBegan:Connect(function(input)
	if string.find("YXCVBNMLKJHGF", input.KeyCode.Name, 1, true) then remote:FireServer(input.KeyCode.Name) end
end)
LUAU

# The lines, twice with the same bytes.
STUDIO_PLAY_PROGRAM="$tmp/play.luau" "$build/studio" play "$tmp/Effects"
live() { { printf 'program %s\n' "$(stat -c %s "$tmp/play.luau")"; cat "$tmp/play.luau" "$1"; } | "$build/bloodstudio-luau" --live --game; }
{
  printf 'screen\t1280\t720\njoin\tJoueur\t0\t5\t0\nstep\t0.05\nstep\t0.05\n'
  for key in Y X C V B N M L K J H G F; do printf 'key\tJoueur\t%s\tdown\nkey\tJoueur\t%s\tup\nstep\t0.3\nstep\t0.3\n' $key $key; done
  for _ in $(seq 20); do printf 'step\t0.2\n'; done
} >"$tmp/orders"
live "$tmp/orders" >"$tmp/a"
live "$tmp/orders" >"$tmp/b"
cmp "$tmp/a" "$tmp/b"
has() { grep -qP -- "$1" "$tmp/a" || { echo "missing: $1" >&2; grep -v '^gui' "$tmp/a" | cut -c1-300 | head -90 >&2; exit 1; }; }
if grep -P '^(fail|log\terror)' "$tmp/a" >&2; then exit 1; fi
lamp="$(awk -F'\t' '$1 == "part" && $3 == 9 && $5 == 4 { print $2; exit }' "$tmp/a")"
has "^fx\t\d+\tPointLight\t$lamp\tAnchored=true\t.*\tRange=10"
has '^mark\t\d+\t1\t255\t0\t255\t1\t255\t255\t0\t1\t\d+\t\d+$'
has "^mark\t\d+\t1\t0\t255\t255\t1\t255\t255\t0\t1\t$lamp\$"
has '^mark\t\d+\t1\t0\t255\t255\t1\t255\t255\t0\t1\t@Joueur$'
test "$(grep -c '^unmark' "$tmp/a")" -eq 2
has '^fx\t\d+\tParticleEmitter\t\d+\tAt=0 2 0 1 0 0 0 1 0 0 0 1\tAnchored=true\tColor=0 0 1 0 0 1 0 1 0 0\tEnabled=false\t'
has '^emit\t\d+\t30$'
burst="$(awk -F'\t' '$1 == "emit" { print $2; exit }' "$tmp/a")"
has "^gone\t$burst\$"
has '^fx\t\d+\tBeam\t\d+\tPart0=\d+\tAt0=0 1 0 [01 ]+\tPart1='"$lamp"'\tAt1=0 1 0 '
has "^fx\t\d+\tPointLight\t$lamp\t.*\tBrightness=8\tColor=1 0 0\t"
has '^fx\t\d+\tLighting\t-1\t.*ClockTime=23'
has '^fx\t\d+\tAtmosphere\t-1\tDensity=0$'
air="$(awk -F'\t' '$3 == "Atmosphere" { print $2; exit }' "$tmp/a")"
has "^gone\t$air\$"
has '^look\t\d+\t288\t0$'
has '^part\t\d+\t-9\t2\t4\t6\t8\t4\t255\t120\t0\t0\t0.1\t'
has '^fx\t\d+\tTrail\t\d+\tPart0=\d+\tAt0=0 1 0 [01 ]+\tPart1=\d+\tAt1=0 -1 0 .*\tLifetime=20\t'
has '^form\t\d+\t0$'
has '^clear\t\d+$'
has '^limb\t\d+\tJoueur\t'
has '^fx\t\d+\tSpotLight\t'
echo "Effect lines passed"

# A spell, from one click to its end: what a game maker sees.
cat >"$tmp/spell.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local Instance, Vector3, CFrame, Color3 = roblox.Instance, roblox.Vector3, roblox.CFrame, roblox.Color3
local game = Instance.new("DataModel")
local world = game:GetService("Workspace")
local function part(class, name, at, size, color)
	local p = Instance.new(class)
	p.Name, p.Anchored, p.CFrame, p.Size, p.Color, p.CanCollide, p.Transparency = name, true, CFrame.new(at), size, color, true, 0
	p.Parent = world
	return p
end
part("Part", "Ground", Vector3.new(0, -0.5, 0), Vector3.new(160, 1, 160), Color3.fromRGB(92, 120, 84))
part("SpawnLocation", "Start", Vector3.new(0, 0.5, 16), Vector3.new(10, 1, 10), Color3.fromRGB(110, 110, 120))
part("Part", "Altar", Vector3.new(0, 3.5, -2), Vector3.new(8, 7, 5), Color3.fromRGB(120, 124, 140))
for i, x in { -12, 12 } do part("Part", "Pillar" .. i, Vector3.new(x, 6, -6), Vector3.new(3, 12, 3), Color3.fromRGB(150, 140, 125)) end
local light = game:GetService("Lighting")
light.ClockTime, light.Ambient, light.OutdoorAmbient = 18.4, Color3.fromRGB(110, 110, 130), Color3.fromRGB(110, 110, 130)
fs.writeFile(process.args[1], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/spell.luau" "$tmp/spell.rbxl"
"$build/studio" import "$tmp/spell.rbxl" "$tmp/Spell" >/dev/null
mkdir -p "$tmp/Spell/src/ServerScriptService"
cat >"$tmp/Spell/src/ServerScriptService/Spell.server.luau" <<'LUAU'
local altar = workspace:WaitForChild("Altar")
local click = Instance.new("ClickDetector", altar)
local function at(place, parent)
	local a = Instance.new("Attachment")
	a.Position, a.Parent = place, parent
	return a
end
click.MouseClick:Connect(function(player)
	print("spell of", player.Name)
	local top = at(Vector3.new(0, 4, 0), altar)
	local sparks = Instance.new("ParticleEmitter")
	sparks.Enabled, sparks.Lifetime, sparks.Speed, sparks.SpreadAngle = false, NumberRange.new(1.5, 2.5), NumberRange.new(6, 12), Vector2.new(60, 60)
	sparks.Acceleration, sparks.LightEmission = Vector3.new(0, -6, 0), 1
	sparks.Color = ColorSequence.new(Color3.fromRGB(255, 230, 120), Color3.fromRGB(255, 80, 20))
	sparks.Size = NumberSequence.new({ NumberSequenceKeypoint.new(0, 1), NumberSequenceKeypoint.new(1, 0) })
	sparks.Parent = top
	sparks:Emit(40)
	local light = Instance.new("PointLight")
	light.Color, light.Brightness, light.Range, light.Parent = Color3.fromRGB(80, 160, 255), 2, 26, top
	local orb = Instance.new("Part")
	orb.Name, orb.Shape, orb.Size, orb.Anchored, orb.CanCollide = "Orb", Enum.PartType.Ball, Vector3.new(2, 2, 2), true, false
	orb.Material, orb.Color = Enum.Material.Neon, Color3.fromRGB(80, 220, 255)
	local high, low = at(Vector3.new(0, 0.8, 0), orb), at(Vector3.new(0, -0.8, 0), orb)
	local trail = Instance.new("Trail")
	trail.Attachment0, trail.Attachment1, trail.Lifetime, trail.LightEmission, trail.FaceCamera = high, low, 1, 1, true
	trail.Color, trail.Transparency, trail.Parent = ColorSequence.new(Color3.fromRGB(0, 255, 160)), NumberSequence.new(0, 1), orb
	local beam = Instance.new("Beam")
	beam.Attachment0, beam.Attachment1, beam.Width0, beam.Width1, beam.FaceCamera = top, at(Vector3.zero, orb), 0.5, 0.5, true
	beam.Color, beam.Transparency, beam.LightEmission, beam.Parent = ColorSequence.new(Color3.fromRGB(190, 60, 255)), NumberSequence.new(0), 1, orb
	local began = os.clock()
	local function place()
		local a = (os.clock() - began) * 3
		orb.Position = Vector3.new(math.cos(a) * 9, 10 + math.sin(a * 2), -2 + math.sin(a) * 5)
	end
	place()
	orb.Parent = workspace
	while os.clock() - began < 3 do place() task.wait() end
	orb:Destroy()
	top:Destroy()
	print("spell over")
end)
-- A key: an explosion, and someone beside it.
local boom = Instance.new("RemoteEvent")
boom.Name, boom.Parent = "Boom", game:GetService("ReplicatedStorage")
boom.OnServerEvent:Connect(function()
	local dummy = Instance.new("Model")
	local body, human = Instance.new("Part"), Instance.new("Humanoid")
	body.Name, body.Size, body.Position, body.Anchored, body.Parent = "HumanoidRootPart", Vector3.new(2, 2, 1), Vector3.new(6, 9, -2), true, dummy
	dummy.PrimaryPart, human.Parent, dummy.Parent = body, dummy, workspace
	human.Died:Connect(function() print("dummy died") dummy:Destroy() end)
	local e = Instance.new("Explosion")
	local hit = {}
	e.Hit:Connect(function(part) table.insert(hit, part.Name) end)
	e.Position, e.BlastRadius, e.Parent = Vector3.new(0, 9, -2), 6, workspace
	task.wait(0.1)
	table.sort(hit)
	print("hit " .. table.concat(hit, " "))
	while e.Parent do task.wait() end
	print("boom over")
end)
LUAU
mkdir -p "$tmp/Spell/src/StarterPlayer/StarterPlayerScripts"
cat >"$tmp/Spell/src/StarterPlayer/StarterPlayerScripts/Hover.client.luau" <<'LUAU'
local screen = Instance.new("ScreenGui")
local button = Instance.new("TextButton")
button.Size, button.Position, button.Text, button.BackgroundColor3 = UDim2.fromOffset(200, 50), UDim2.fromOffset(20, 0), "Spell", Color3.fromRGB(200, 40, 60)
button.Parent, screen.Parent = screen, game:GetService("Players").LocalPlayer:WaitForChild("PlayerGui")
button.MouseEnter:Connect(function(x, y) print("enter", x, y) button.BackgroundColor3 = Color3.fromRGB(40, 200, 60) end)
button.MouseLeave:Connect(function() print("leave") button.BackgroundColor3 = Color3.fromRGB(200, 40, 60) end)
local boom = game:GetService("ReplicatedStorage"):WaitForChild("Boom")
local input = game:GetService("UserInputService")
input.InputBegan:Connect(function(key)
	if key.KeyCode == Enum.KeyCode.X then print("mouse", input:GetMouseLocation()) boom:FireServer() end
end)
-- What the camera sees: each key makes an effect, changes it, then removes it.
local lighting = game:GetService("Lighting")
local function lens(key, class, values)
	local made
	input.InputBegan:Connect(function(pressed)
		if pressed.KeyCode ~= key then return end
		if made then made:Destroy() made = nil return end
		made = Instance.new(class)
		made.Enabled, made.Parent = false, lighting
		task.wait(0.1)
		for name, value in values do made[name] = value end
		made.Enabled = true
	end)
end
lens(Enum.KeyCode.B, "BlurEffect", { Size = 30 })
lens(Enum.KeyCode.N, "DepthOfFieldEffect", { FocusDistance = 5, InFocusRadius = 5, FarIntensity = 1, NearIntensity = 0 })
lens(Enum.KeyCode.M, "SunRaysEffect", { Intensity = 1, Spread = 1 })
input.InputBegan:Connect(function(key)
	if key.KeyCode == Enum.KeyCode.C then lighting.ClockTime, lighting.GeographicLatitude = 12, -54 end
end)
LUAU

[[ -x "$build/BloodStudio" ]] || { echo "Run make native first" >&2; exit 2; }
[[ -x "$build/bloodstudio-view" ]] || { echo "SKIP: no bloodstudio-view on this machine (OpenGL files are missing)"; exit 0; }
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
STUDIO_PLAY_PROGRAM="$tmp/play.luau" "$build/studio" play "$tmp/Spell"
{
  printf 'screen\t1280\t720\njoin\tJoueur\t0\t5\t16\nstep\t0.05\nstep\t0.05\n'
  printf 'mouse\tJoueur\t60\t80\nstep\t0.05\nmouse\tJoueur\t600\t300\nstep\t0.05\nmouse\tJoueur\nstep\t0.05\n'
  printf 'key\tJoueur\tX\tdown\nstep\t0.05\n'
  for _ in $(seq 30); do printf 'step\t0.1\n'; done
  for key in B N M; do printf 'key\tJoueur\t%s\tdown\nstep\t0.1\nstep\t0.1\n' $key; done
} >"$tmp/orders"
live "$tmp/orders" >"$tmp/a"
live "$tmp/orders" >"$tmp/b"
cmp "$tmp/a" "$tmp/b"
if grep -P '^(fail|log\terror)' "$tmp/a" >&2; then exit 1; fi
has 'enter 60 22$'
has 'leave$'
has 'mouse 600, 300$'
has 'hit Altar HumanoidRootPart$'
has 'dummy died$'
has 'boom over$'
has '^fx\t\d+\tExplosion\t-1\t.*BlastRadius=6\t.*Position=0 9 -2\tTimeScale=1\tVisible=true$'
has '^fx\t\d+\tBlurEffect\t-1\tEnabled=true\tSize=30$'
has '^fx\t\d+\tDepthOfFieldEffect\t-1\tEnabled=true\tFarIntensity=1\tFocusDistance=5\tInFocusRadius=5\tNearIntensity=0$'
has '^fx\t\d+\tSunRaysEffect\t-1\tEnabled=true\tIntensity=1\tSpread=1$'
echo "Pointer and explosion lines passed"

mkdir -p "$tmp/home"
window() { # KIND GAME
  local bad=
  mkdir -p "$tmp/shots"
  env -u ROBLOX_API_KEY HOME="$tmp/home" XDG_RUNTIME_DIR="$tmp/home" XDG_CONFIG_HOME="$tmp/home/config" TMPDIR="$tmp/home" \
    GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory BLOODSTUDIO_TEST_FULL="$1" \
    timeout 90 "$build/test-display" "$build/BloodStudio" --game-test "$tmp/shots" "$2/studio.game" >"$tmp/log" 2>&1 || bad=1
  [[ -z "$out" ]] || { mkdir -p "$out"; cp "$tmp/shots"/*.png "$out/" || true; }
  [[ -z "$bad" ]] && grep -q "Effects OK" "$tmp/log" || { cat "$tmp/log" >&2; exit 1; }
  if grep "screen not drawn" "$tmp/log" >&2; then exit 1; fi
  grep "^effects" "$tmp/log"
}
window effects "$tmp/Effects"
# The sun rays and the focus need the whole drawing, even without a card.
BLOODSTUDIO_VIEW_WHOLE=1 window spell "$tmp/Spell"
echo "Effects test passed"
