-- Headless local playtest for a Rojo-built place. Does not publish or start Roblox.
local fs = require("@lune/fs")
local roblox = require("@lune/roblox")
local process = require("@lune/process")

local placePath = process.args[1]
local scriptPath = process.args[2]
if not placePath then
	error("usage: lune run tools/playtest.luau PLACE.rbxl [SCRIPT.luau]")
end

local game = roblox.deserializePlace(fs.readFile(placePath))

local function count(root)
	local n = 1
	for _, child in root:GetChildren() do
		n += count(child)
	end
	return n
end

local instances = count(game)
local workspace = game:FindFirstChild("Workspace")
local scripts = game:FindFirstChild("ServerScriptService")
local gui = game:FindFirstChild("StarterGui")
local jump = scripts and scripts:FindFirstChild("Jump")
local victory = scripts and scripts:FindFirstChild("Victory")
local trail = gui and gui:FindFirstChild("TrailGuide")
local finish = workspace and workspace:FindFirstChild("Finish")
local start = workspace and workspace:FindFirstChild("Start")
local jumpLab = jump ~= nil or victory ~= nil or trail ~= nil

local jumpHeight = nil
if scriptPath and fs.isFile(scriptPath) then
	local source = fs.readFile(scriptPath)
	jumpHeight = tonumber(string.match(source, "JUMP_HEIGHT%s*=%s*(%d+)"))
elseif jump and jump.Source then
	jumpHeight = tonumber(string.match(jump.Source, "JUMP_HEIGHT%s*=%s*(%d+)"))
end

local ok = instances > 1
if jumpLab then
	ok = jump ~= nil and victory ~= nil and trail ~= nil and finish ~= nil and start ~= nil
end

print(string.format(
	'{"ok":%s,"instances":%d,"jumpLab":%s,"jumpHeight":%s,"jump":%s,"victory":%s,"trailGuide":%s,"start":%s,"finish":%s}',
	tostring(ok),
	instances,
	tostring(jumpLab),
	jumpHeight and tostring(jumpHeight) or "null",
	tostring(jump ~= nil),
	tostring(victory ~= nil),
	tostring(trail ~= nil),
	tostring(start ~= nil),
	tostring(finish ~= nil)
))

if not ok then
	process.exit(1)
end
