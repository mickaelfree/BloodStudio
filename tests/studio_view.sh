#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The full picture (studio/view) in the window: shapes, textures and light of an
# invented place, in the edited view and in a play. With an argument, the
# pictures of the window go there. Nothing here can reach Roblox.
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

# A mesh in the text form 1.00, and a picture of one point.
mkdir -p "$tmp/assets"
{
  printf 'version 1.00\n8\n'
  tri() { for p in "$@"; do printf '[%s][0,1,0][0,0,0]' "$p"; done; }
  top=0,1,0 a=-1,-1,-1 b=1,-1,-1 c=1,-1,1 d=-1,-1,1 low=0,-1.5,0
  tri $top $b $a; tri $top $c $b; tri $top $d $c; tri $top $a $d; tri $low $a $b; tri $low $b $c; tri $low $c $d; tri $low $d $a
} >"$tmp/assets/501"
echo iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg== | base64 -d >"$tmp/assets/502"
cat >"$tmp/seed.luau" <<'LUAU'
local fs, process, roblox = require("@lune/fs"), require("@lune/process"), require("@lune/roblox")
local Instance, Vector3, CFrame, Color3, Enum = roblox.Instance, roblox.Vector3, roblox.CFrame, roblox.Color3, roblox.Enum
local game = Instance.new("DataModel")
local world, server = game:GetService("Workspace"), game:GetService("ServerScriptService")
local function part(class, name, at, size, color)
	local p = Instance.new(class)
	p.Name, p.Anchored, p.CFrame, p.Size, p.Color, p.CanCollide, p.Transparency = name, true, at, size, color, true, 0
	p.Parent = world
	return p
end
part("Part", "Ground", CFrame.new(0, -0.5, 0), Vector3.new(120, 1, 120), Color3.fromRGB(90, 150, 90))
part("SpawnLocation", "Start", CFrame.new(0, 0.5, 20), Vector3.new(12, 1, 12), Color3.fromRGB(150, 150, 160))
part("Part", "Ball", CFrame.new(-8, 3, 4), Vector3.new(6, 6, 6), Color3.fromRGB(240, 190, 40)).Shape = Enum.PartType.Ball
part("Part", "Tube", CFrame.new(-16, 3, 4), Vector3.new(6, 5, 5), Color3.fromRGB(60, 110, 230)).Shape = Enum.PartType.Cylinder
part("WedgePart", "Slope", CFrame.new(16, 2, 4), Vector3.new(6, 4, 8), Color3.fromRGB(220, 80, 60))
part("Part", "Glow", CFrame.new(0, 5, -6), Vector3.new(2, 10, 2), Color3.fromRGB(90, 230, 255)).Material = Enum.Material.Neon
local gem = part("MeshPart", "Gem", CFrame.new(8, 4, 4), Vector3.new(5, 6, 5), Color3.fromRGB(230, 70, 200))
gem.MeshId, gem.TextureID = "rbxassetid://501", "rbxassetid://502"
part("Part", "Gone", CFrame.new(0, 4, 8), Vector3.new(4, 8, 4), Color3.fromRGB(20, 20, 20))
part("MeshPart", "Pet", CFrame.new(0, 0, 0), Vector3.new(5, 6, 5), Color3.fromRGB(230, 70, 200)).Parent = game:GetService("ReplicatedStorage")
game:GetService("ReplicatedStorage"):FindFirstChild("Pet").MeshId = "rbxassetid://501"
local s = Instance.new("Script")
s.Name, s.Parent = "Main", server
s.Source = [[
workspace.Gone:Destroy()
print("loading")
warn("careful")
local ball = workspace.Ball
local twin = ball:Clone()
twin.Name, twin.Position = "Twin", Vector3.new(8, 11, -4)
twin.Parent = workspace
local kept = game:GetService("ReplicatedStorage").Pet:Clone()
kept.Position = Vector3.new(-12, 11, -4)
kept.Parent = workspace
while true do
	task.wait()
	ball.Position = Vector3.new(-8, 4 + math.sin(os.clock() * 3), 4)
end
]]
fs.writeFile(process.args[1], roblox.serializePlace(game))
LUAU
"$lune" run "$tmp/seed.luau" "$tmp/shapes.rbxl"
"$build/studio" import "$tmp/shapes.rbxl" "$tmp/Shapes" >/dev/null

mkdir -p "$tmp/home" "$tmp/shots"
HOME="$tmp/home" XDG_RUNTIME_DIR="$tmp/home" XDG_CONFIG_HOME="$tmp/home/config" TMPDIR="$tmp/home" BLOODSTUDIO_ASSETS="$tmp/assets" BLOODSTUDIO_TEST_FULL=1 \
  GSK_RENDERER=cairo GTK_A11Y=none GTK_THEME=Adwaita:dark GSETTINGS_BACKEND=memory \
  timeout 60 "$build/test-display" "$build/BloodStudio" --game-test "$tmp/shots" "$tmp/Shapes/studio.game" >"$tmp/log" 2>&1 || bad=1
[[ -z "$out" ]] || { mkdir -p "$out"; cp "$tmp/shots"/*.png "$out/" || true; }
[[ -z "${bad:-}" ]] && grep -q "Full OK" "$tmp/log" || { cat "$tmp/log" >&2; exit 1; }
grep "^full" "$tmp/log"
grep -q complet "$tmp/home/config/BloodStudio/rendu"
echo "Full picture test passed"
