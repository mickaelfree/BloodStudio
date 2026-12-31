-- SPDX-License-Identifier: GPL-3.0-only
-- Tests of the test tools: the reader against Lune, the comparator against
-- deliberate differences, the generator against itself.
-- Usage: lune run selftest GAMES_DIR FIXTURES_DIR
local fs = require("@lune/fs")
local process = require("@lune/process")
local roblox = require("@lune/roblox")
local format = require("./format")
local lz4 = require("./lz4")
local compare = require("./compare")
local generate = require("./generate")

local games, fixtures = process.args[1], process.args[2]
local count = 0
local function check(ok: any, what: string)
	count += 1
	if not ok then error("selftest: " .. what, 0) end
end
local function game(name: string): string return fs.readFile(games .. "/" .. name .. ".rbxl") end
-- Exactly one kind of difference, and it names the right thing.
local function differs(a: string, b: string, words: string, changes: any)
	local list = compare.files(a, b, changes)
	check(#list > 0, "not seen: " .. words)
	for _, line in list do
		if string.find(line, words, 1, true) then return end
	end
	error("selftest: expected '" .. words .. "' in:\n  " .. table.concat(list, "\n  "), 0)
end
local function same(a: string, b: string, what: string, changes: any)
	local list = compare.files(a, b, changes)
	check(#list == 0, what .. ":\n  " .. table.concat(list, "\n  "))
end

--------------------------------------------------------------------- LZ4
for _, text in { "", "a", string.rep("a", 5000), string.rep("abcdefg", 999), "abc" .. string.rep("\0", 70000) .. "xyz", generate.Obby() } do
	check(lz4.unpack(lz4.pack(text), #text) == text, "LZ4 round trip")
	check(not pcall(lz4.unpack, lz4.pack(text), #text + 1), "LZ4 wrong size accepted")
end

--------------------------------------------------------------- generator
for _, name in generate.names do
	if name ~= "Huge" then check((generate :: any)[name]() == game(name), name .. " is not repeatable") end
	local file = format.read(game(name))
	same(game(name), game(name), name .. " differs from itself")
	if name == "Huge" then check(#file.nodes >= 50000, "Huge is too small") end
end

---------------------------------------- the reader agrees with Lune, on every value it knows
local function known(value: any, instances: any): string?
	local kind = typeof(value)
	if kind == "string" then return value end
	if kind == "boolean" then return tostring(value) end
	if kind == "Vector3" then return `{format.f32(value.X)} {format.f32(value.Y)} {format.f32(value.Z)}` end
	if kind == "Vector2" then return `{format.f32(value.X)} {format.f32(value.Y)}` end
	if kind == "UDim2" then return `{format.f32(value.X.Scale)} {value.X.Offset} {format.f32(value.Y.Scale)} {value.Y.Offset}` end
	if kind == "UDim" then return `{format.f32(value.Scale)} {value.Offset}` end
	if kind == "EnumItem" then return tostring(value.Value) end
	if kind == "NumberRange" then return `{format.f32(value.Min)} {format.f32(value.Max)}` end
	if kind == "CFrame" then
		local parts = { value:GetComponents() }
		for i, part in parts do parts[i] = format.f32(part + 0) end
		return table.concat(parts, " ")
	end
	return nil
end
local compared = 0
local function against(data: string, name: string)
	local file = format.read(data)
	local opened: any
	if #file.roots > 0 and string.find(name, "%.rbxl$") then opened = roblox.deserializePlace(data):GetChildren() else opened = roblox.deserializeModel(data) end
	local function walk(nodes: any, instances: any)
		check(#nodes == #instances, name .. ": number of children")
		for i, node in nodes do
			local instance = instances[i]
			check(node.class == instance.ClassName and node.name == instance.Name, name .. ": object " .. node.name)
			for property, column in node.group.columns do
				local ok, value = pcall(function() return instance[property] end)
				if not ok or value == nil then continue end
				local mine = column.values and column.values[node.index]
				if column.kind == "Ref" then
					check(mine.name == value.Name and mine.class == value.ClassName, name .. ": link " .. property)
					compared += 1
				elseif column.kind == "int32" or column.kind == "float32" or column.kind == "float64" then
					local number = tonumber(mine)
					check(number == value or math.abs(number :: number - value) <= math.abs(value) * 1e-6 or mine == "nan" or value ~= value, `{name}: {property} {mine} {value}`)
					compared += 1
				else
					local text = known(value, nil)
					if text and (column.kind ~= "CFrame" or not string.find(text .. mine, "%-0 ")) then
						-- Lune rounds nothing, so the texts are equal. -0 has two spellings.
						local clean = string.gsub(text .. " ", "%-0 ", "0 ")
						local mineClean = string.gsub(tostring(mine) .. " ", "%-0 ", "0 ")
						check(clean == mineClean, `{name}: {node.name}.{property} {string.sub(mineClean, 1, 90)} / {string.sub(clean, 1, 90)}`)
						compared += 1
					end
				end
			end
			walk(node.children, instance:GetChildren())
		end
	end
	walk(file.roots, opened)
end
for _, name in { "Obby", "City", "Interface", "Island", "Scripts", "Modern" } do against(game(name), name .. ".rbxl") end
local files = fs.readDir(fixtures)
table.sort(files)
check(#files == 60, "rbx-test-files must give 60 binary files, found " .. #files)
for _, name in files do
	local data = fs.readFile(fixtures .. "/" .. name)
	against(data, name)
	same(data, data, name .. " differs from itself")
	-- The packing is not part of the game.
	for _, packing in { "raw", "lz4", "zstd" } do
		local chunks, classes, objects = format.chunks(data)
		for _, chunk in chunks do
			if chunk.name ~= "END\0" then chunk.packing = packing end
		end
		same(data, format.pack(chunks, classes, objects), name .. " repacked as " .. packing)
	end
end
check(compared > 10000, "too few values compared with Lune: " .. compared)

------------------------------------------------------ deliberate differences
-- Lune edits the game; the comparator must see it, and accept it when announced.
local function edit(data: string, change: (any) -> ()): string
	local place = roblox.deserializePlace(data)
	change(place)
	return roblox.serializePlace(place)
end
local obby = edit(game("Obby"), function() end)
local city = edit(game("City"), function() end)
local function map(place: any): any return place.Workspace.Map end

local cases: { { any } } = {
	{ "Map/Door.Transparency", function(p) map(p).Door.Transparency = 0.5 end, { { "set", "Workspace/Map/Door", "Transparency", "float32", "0.5" } } },
	{ "Map/Step[3].Transparency", function(p) map(p):GetChildren()[3].Transparency = 0.375001 end, { { "set", "Workspace/Map/Step[3]", "Transparency", "float32", "0.375001" } } },
	{ "Map/Door.size", function(p) map(p).Door.Size = roblox.Vector3.new(4, 8, 2) end, { { "set", "Workspace/Map/Door", "size", "Vector3", "4 8 2" } } },
	{ "Main.Source", function(p) p.ServerScriptService.Main.Source ..= " " end, { { "set", "ServerScriptService/Main", "Source", "string", string.rep("?", 0) } } },
	{ "OldWall: missing", function(p) map(p).OldWall:Destroy() end, { { "remove", "Workspace/Map/OldWall" } } },
	{ "Furniture/Chair: unexpected", function(p) map(p).Chair.Parent = p.Workspace.Furniture end, { { "move", "Workspace/Map/Chair", "Workspace/Furniture" } } },
	{ "Map/Bench: unexpected", function(p) map(p).Chair.Name = "Bench" end, { { "rename", "Workspace/Map/Chair", "Bench" } } },
	{ "Map/Chair: missing", function(p) map(p).Chair.Name = "Bench" end, { { "rename", "Workspace/Map/Chair", "Bench" } } },
	{ "Map/New: unexpected", function(p) local f = roblox.Instance.new("Folder"); f.Name = "New"; f.Parent = map(p) end, { { "add", "Workspace/Map", "Folder", "New" } } },
}
for _, case in cases do
	local changed = edit(obby, case[2])
	differs(obby, changed, case[1])
	local expected = case[3]
	if expected[1][3] == "Source" then expected[1][5] = roblox.deserializePlace(changed).ServerScriptService.Main.Source end
	same(obby, changed, "announced change " .. case[1], expected)
	check(#compare.files(obby, obby, expected) > 0, "a change that did not happen: " .. case[1])
end
-- One change too many beside an announced one.
local two = edit(obby, function(p) map(p).Door.Transparency = 0.5; map(p).OldWall.Transparency = 0.5 end)
differs(obby, two, "OldWall.Transparency", { { "set", "Workspace/Map/Door", "Transparency", "float32", "0.5" } })
-- Links: to another object of the same name, to nothing, and to a removed object.
differs(city, edit(city, function(p)
	local rooms = p.Workspace.Town:GetChildren()
	rooms[1].PrimaryPart = rooms[2].PrimaryPart
end), "House.PrimaryPart")
differs(city, edit(city, function(p) p.ReplicatedStorage.Links:GetChildren()[2].Value = nil end), "Owner[2].Value")
differs(city, edit(city, function(p) p.Workspace.Town.House:RemoveTag("House") end), "House.Tags")
differs(city, edit(city, function(p) p.Workspace.Town.House:SetAttribute("Price", 1) end), "House.AttributesSerialize")
local orphan = edit(city, function(p) p.Workspace.Town.House.PrimaryPart:Destroy() end)
local paths = format.paths(format.read(city))
local wall = ""
for node, path in paths do
	if node.class == "Model" and path == "Workspace/Town/House" then wall = paths[format.get(node, "PrimaryPart")] end
end
same(city, orphan, "links to a removed object become empty", { { "remove", wall } })
-- Order, and swapped twins.
differs(obby, edit(obby, function(p)
	local list = map(p):GetChildren()
	for _, item in list do item.Parent = nil end
	for i = #list, 1, -1 do list[i].Parent = map(p) end
end), "order changed")

-- Differences that only exist in the bytes.
local function patch(data: string, change: (any) -> any): string
	local chunks, classes, objects = format.chunks(data)
	local out = {}
	for _, chunk in chunks do
		local new = change(chunk)
		if new ~= false then table.insert(out, chunk) end
	end
	return format.pack(out, classes, objects)
end
local future = game("Future")
differs(future, patch(future, function(c) return c.name ~= "NEW1" end), "unknown chunks changed")
differs(future, patch(future, function(c) if c.name == "SIGN" then c.data = string.gsub(c.data, "s", "t", 1) end end), "unknown chunks changed")
differs(future, patch(future, function(c) if string.find(c.data, "FutureThing", 1, true) then c.data = string.gsub(c.data, "\3$", "\4") end end), "FutureThing: unknown column changed")
differs(future, patch(future, function(c) return not string.find(c.data, "FutureThing", 1, true) end), "FutureThing: property lost")
differs(obby, patch(obby, function(c) return not string.find(c.data, "Anchored", 1, true) end), "Anchored: property lost")
differs(patch(obby, function(c) return not string.find(c.data, "Anchored", 1, true) end), obby, "Anchored: property appeared")
local island = game("Island")
local swapped = patch(island, function(c)
	if c.name == "SSTR" then
		local version, n = string.unpack("<I4I4", c.data)
		local at, items = 9, {}
		for i = 1, n do
			local hash, text, next_ = string.unpack("<c16s4", c.data, at)
			items[i], at = string.pack("<c16s4", hash, text), next_
		end
		items[1], items[2] = items[2], items[1]
		c.data = string.pack("<I4I4", version, n) .. table.concat(items)
	end
end)
differs(island, swapped, "PhysicalConfigData")

----------------------------------------------------- the reader refuses damage
local function refused(data: string, what: string)
	check(not pcall(format.read, data), "accepted: " .. what)
end
refused("", "empty")
refused(string.sub(obby, 1, #obby - 1), "cut by one byte")
refused(obby .. "\0", "one more byte")
refused("<roblox xml", "XML")
refused(string.sub(obby, 1, 16) .. string.pack("<i4", 1) .. string.sub(obby, 21), "wrong class count")
refused(patch(obby, function(c) return c.name ~= "PRNT" end), "no PRNT")
refused(patch(obby, function(c) return not (c.name == "INST" and string.find(c.data, "Folder", 1, true)) end), "missing class")
refused(patch(obby, function(c) if c.name == "PROP" then c.data ..= "\0" end end), "extra byte in a column")
refused(patch(obby, function(c) if c.name == "PROP" then c.data = string.sub(c.data, 1, -2) end end), "short column")
refused(patch(obby, function(c)
	-- First object under itself: it is number 0 or close, so 0 -> its own number.
	if c.name == "PRNT" then
		local n = string.unpack("<I4", c.data, 2)
		c.data = string.sub(c.data, 1, 5 + n * 4) .. string.sub(c.data, 6, 5 + n * 4)
	end
end), "objects inside themselves")

print(`tools ok: {count} checks, {compared} values equal to Lune's`)
