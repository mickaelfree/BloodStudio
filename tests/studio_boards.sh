#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# BillboardGui and SurfaceGui of an invented game in the window: in the edited
# place, then in a play, where scripts copy and change them, and a button on a
# wall is clicked. With an argument, the pictures go there.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build"
out="${1:-}"
[[ -x "$build/BloodStudio" && -x "$build/studio" && -x "$build/bloodstudio-luau" ]] || { echo "Run make game-tools native first" >&2; exit 2; }
[[ -x "$build/bloodstudio-view" ]] || { echo "SKIP: no bloodstudio-view on this machine (OpenGL files are missing)"; exit 0; }
lune="$build/tools/lune"
[[ -x "$lune" ]] || bash "$root/tools/install-rojo-lune.sh" "$build/tools" >/dev/null
[[ -x "$build/test-display" ]] || cc -std=c17 -O2 "$root/tests/wayland_test.c" -o "$build/test-display"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/seed.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local Instance, Vector3, Vector2, CFrame, Color3, Enum, UDim2, UDim = roblox.Instance, roblox.Vector3, roblox.Vector2, roblox.CFrame, roblox.Color3, roblox.Enum, roblox.UDim2, roblox.UDim
local game = Instance.new("DataModel")
local world = game:GetService("Workspace")
local function new(class, props, parent)
	local i = Instance.new(class)
	for k, v in props do i[k] = v end
	i.Parent = parent
	return i
end
local function part(name, at, size, color, parent)
	return new("Part", { Name = name, Anchored = true, CFrame = at, Size = size, Color = color, CanCollide = true, Transparency = 0 }, parent or world)
end
part("Ground", CFrame.new(0, -0.5, 0), Vector3.new(120, 1, 120), Color3.fromRGB(90, 150, 90))
new("SpawnLocation", { Name = "Start", Anchored = true, CFrame = CFrame.new(0, 0.5, 20), Size = Vector3.new(12, 1, 12), Transparency = 0, CanCollide = true }, world)
local wall = part("Shop", CFrame.new(-6, 5, 0), Vector3.new(12, 8, 1), Color3.fromRGB(120, 80, 60))
local sign = new("SurfaceGui", { Name = "Sign", Enabled = true, CanvasSize = Vector2.new(600, 400), Face = Enum.NormalId.Back, LightInfluence = 0, Brightness = 1, AlwaysOnTop = false, MaxDistance = 0, Active = true }, wall)
local function label(class, text, pos, size, back, parent, props)
	local l = new(class, { Name = text, Text = text, Position = pos, Size = size, BackgroundColor3 = back, BackgroundTransparency = 0, BorderSizePixel = 0, TextColor3 = Color3.fromRGB(255, 255, 255), TextSize = 48, Visible = true, TextTransparency = 0 }, parent)
	for k, v in props or {} do l[k] = v end
	return l
end
label("TextLabel", "Egg shop", UDim2.new(0, 0, 0, 0), UDim2.new(1, 0, 0.3, 0), Color3.fromRGB(40, 60, 120), sign, {})
local buy = label("TextButton", "Buy 50", UDim2.new(0.2, 0, 0.5, 0), UDim2.new(0.6, 0, 0.3, 0), Color3.fromRGB(40, 180, 90), sign, { Active = true })
new("ImageLabel", { Name = "Coin", Image = "rbxassetid://601", Position = UDim2.new(0.02, 0, 0.5, 0), Size = UDim2.new(0.15, 0, 0.3, 0), BackgroundTransparency = 1, ImageTransparency = 0, ImageColor3 = Color3.fromRGB(255, 255, 255), Visible = true }, sign)
new("UICorner", { CornerRadius = UDim.new(0, 30) }, buy)
local ranks = part("Ranks", CFrame.new(-20, 5, 0), Vector3.new(10, 8, 1), Color3.fromRGB(120, 80, 60))
local board = new("SurfaceGui", { Name = "Board", Enabled = true, CanvasSize = Vector2.new(500, 400), Face = Enum.NormalId.Back, LightInfluence = 0, Brightness = 1, AlwaysOnTop = false, MaxDistance = 0, Active = true }, ranks)
local list = new("ScrollingFrame", { Name = "List", Size = UDim2.new(1, 0, 1, 0), CanvasSize = UDim2.new(0, 0, 0, 800), BackgroundTransparency = 1, BorderSizePixel = 0, ScrollingEnabled = true, ScrollBarThickness = 12, Visible = true }, board)
label("TextLabel", "First", UDim2.new(0, 0, 0, 0), UDim2.new(1, 0, 0, 380), Color3.fromRGB(0, 210, 220), list, {})
label("TextLabel", "Last", UDim2.new(0, 0, 0, 400), UDim2.new(1, 0, 0, 400), Color3.fromRGB(0, 0, 250), list, {})
local pet = part("Pet", CFrame.new(8, 2, 4), Vector3.new(4, 4, 4), Color3.fromRGB(240, 190, 40))
local tag = new("BillboardGui", { Name = "Tag", Enabled = true, Size = UDim2.new(6, 0, 2, 0), StudsOffset = Vector3.new(0, 4, 0), LightInfluence = 0, Brightness = 1, AlwaysOnTop = false, MaxDistance = 0, Active = true }, pet)
label("TextLabel", "Golden Cat", UDim2.new(0, 0, 0, 0), UDim2.new(1, 0, 0.6, 0), Color3.fromRGB(0, 0, 0), tag, { TextScaled = true, BackgroundTransparency = 1, TextColor3 = Color3.fromRGB(255, 220, 90), TextStrokeTransparency = 0 })
label("TextLabel", "+120 / s", UDim2.new(0, 0, 0.6, 0), UDim2.new(1, 0, 0.4, 0), Color3.fromRGB(20, 20, 30), tag, { TextScaled = true })
local head = new("BillboardGui", { Name = "NameTag", Enabled = true, Size = UDim2.new(4, 0, 1, 0), StudsOffset = Vector3.new(0, 2, 0), LightInfluence = 0, Brightness = 1, AlwaysOnTop = true, MaxDistance = 0, Active = false }, game:GetService("ReplicatedStorage"))
label("TextLabel", "Player", UDim2.new(0, 0, 0, 0), UDim2.new(1, 0, 1, 0), Color3.fromRGB(150, 60, 230), head, { TextScaled = true })
new("Script", { Name = "Main", Source = [[
local wall, pet = workspace.Shop, workspace.Pet
local twin = pet:Clone()
twin.Name, twin.Position = "Twin", Vector3.new(15, 2, 4)
twin.Tag["Golden Cat"].Text = "Copied Cat"
twin.Parent = workspace
local n = 0
wall.Sign["Buy 50"].MouseButton1Click:Connect(function()
	n += 1
	print("sold", n)
	wall.Sign["Egg shop"].Text = "Sold " .. n
	wall.Sign["Egg shop"].BackgroundColor3 = Color3.fromRGB(240, 50, 170)
	task.wait(0.2)
	local glass = Instance.new("Part")
	glass.Name, glass.Anchored, glass.Transparency = "Glass", true, 0.9
	glass.Size, glass.Position = Vector3.new(12, 8, 0.2), Vector3.new(-6, 5, 2)
	local click = Instance.new("ClickDetector", glass)
	click.MouseClick:Connect(function() print("glass touched") end)
	glass.Parent = workspace
end)
game.Players.PlayerAdded:Connect(function(who)
	who.CharacterAdded:Connect(function(body)
		local tag = game.ReplicatedStorage.NameTag:Clone()
		tag.Parent = body:WaitForChild("Head")
	end)
end)
]] }, game:GetService("ServerScriptService"))
new("LocalScript", { Name = "Badge", Source = [[
local twin = workspace:WaitForChild("Twin")
local board = Instance.new("BillboardGui")
board.Name, board.Size, board.StudsOffset, board.Adornee = "Badge", UDim2.new(0, 90, 0, 30), Vector3.new(0, 7, 0), twin
local text = Instance.new("TextLabel", board)
text.Size, text.BackgroundColor3, text.Text, text.TextScaled = UDim2.new(1, 0, 1, 0), Color3.fromRGB(255, 140, 0), "0", true
board.Parent = game.Players.LocalPlayer:WaitForChild("PlayerGui")
local n = 0
while task.wait(0.1) do
	n += 1
	text.Text = "Level " .. n
end
]] }, game:GetService("StarterPlayer"):FindFirstChild("StarterPlayerScripts") or new("StarterPlayerScripts", {}, game:GetService("StarterPlayer")))
fs.writeFile(process.args[1], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/seed.luau" "$tmp/boards.rbxl"
"$build/studio" import "$tmp/boards.rbxl" "$tmp/Boards" >/dev/null
mkdir -p "$tmp/home" "$tmp/shots" "$tmp/assets"
# A picture of four yellow points.
echo iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAIAAAD91JpzAAAAEElEQVR4nGP49VoDiBggFAA8wgg1Z+j9SwAAAABJRU5ErkJggg== | base64 -d >"$tmp/assets/601"
bad=
env -u ROBLOX_API_KEY HOME="$tmp/home" XDG_RUNTIME_DIR="$tmp/home" XDG_CONFIG_HOME="$tmp/home/config" TMPDIR="$tmp/home" \
  GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory BLOODSTUDIO_ASSETS="$tmp/assets" BLOODSTUDIO_TEST_FULL=boards \
  timeout 90 "$build/test-display" "$build/BloodStudio" --game-test "$tmp/shots" "$tmp/Boards/studio.game" >"$tmp/log" 2>&1 || bad=1
[[ -z "$out" ]] || { mkdir -p "$out"; cp "$tmp/shots"/*.png "$out/" || true; }
[[ -z "$bad" ]] && grep -q "Boards OK" "$tmp/log" || { cat "$tmp/log" >&2; exit 1; }
if grep "screen not drawn" "$tmp/log" >&2; then exit 1; fi
grep "^boards" "$tmp/log"
echo "Boards test passed"
