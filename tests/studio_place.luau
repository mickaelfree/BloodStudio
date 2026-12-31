-- SPDX-License-Identifier: GPL-3.0-only
-- Reopen a built place, compile every script and run the pure modules.
local fs = require("@lune/fs")
local luau = require("@lune/luau")
local process = require("@lune/process")
local roblox = require("@lune/roblox")

local place = roblox.deserializePlace(fs.readFile(process.args[1]))
local scripts, spawns = 0, 0
for _, item in place:GetDescendants() do
	if item.ClassName == "SpawnLocation" then
		spawns += 1
	elseif item.ClassName == "Script" or item.ClassName == "LocalScript" or item.ClassName == "ModuleScript" then
		local bytecode = luau.compile(item.Source)
		scripts += 1
		if item.ClassName == "ModuleScript" and string.sub(item.Source, 1, 9) == "--!strict" then
			assert(type(luau.load(bytecode)()) == "table", item.Name .. " must return a table")
		end
	end
end
assert(place:GetService("Workspace") and spawns > 0, "a spawn is missing")
assert(scripts > 0, "no script found")
print(string.format("reopened %s: %d scripts compiled, %d spawn", process.args[1], scripts, spawns))
