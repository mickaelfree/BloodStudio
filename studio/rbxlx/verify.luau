-- SPDX-License-Identifier: GPL-3.0-only
-- The comparisons of verify.sh, made by Lune.
--   verify.luau same A B            same tree, same values
--   verify.luau base STYLE OUT      write an existing game (full: every property, sparse: few)
--   verify.luau graft BASE XML OUT PATHS
local fs = require("@lune/fs")
local process = require("@lune/process")
local roblox = require("@lune/roblox")
local database = roblox.getReflectionDatabase()

local mode = process.args[1]

local function open(path: string)
	return roblox.deserializePlace(fs.readFile(path))
end

-- Every property Lune can read, for one class.
local known = {}
local function properties(class: string): { string }
	if known[class] then return known[class] end
	local names, up = {}, class
	while up do
		local info = database:FindClass(up)
		for name in info.Properties do
			if name ~= "Parent" and not table.find(names, name) then table.insert(names, name) end
		end
		up = info.Superclass
	end
	table.sort(names)
	known[class] = names
	return names
end

-- Lune adds a Camera and a Terrain to every Workspace it opens. They are in none of our files.
local function children(item: any): { any }
	local out = {}
	for _, child in item:GetChildren() do if child.ClassName ~= "Camera" and child.ClassName ~= "Terrain" then table.insert(out, child) end end
	return out
end

local compared, values = 0, 0
local function read(item: any, name: string): string?
	local found, value = pcall(function() return item[name] end)
	if not found then return nil end
	if typeof(value) == "Instance" then return `Instance {value:GetFullName()}` end
	return `{typeof(value)} {tostring(value)}`
end

local function same(a: any, b: any)
	local where = a:GetFullName()
	assert(a.ClassName == b.ClassName and a.Name == b.Name, `{where}: became {b.ClassName} {b.Name}`)
	compared += 1
	for _, name in properties(a.ClassName) do
		-- Identity of an object in one file, not a value of the game.
		if name == "UniqueId" or name == "HistoryId" then continue end
		local left, right = read(a, name), read(b, name)
		assert(left == right, `{where}.{name}: {left} became {right}`)
		if left then values += 1 end
	end
end

local function same_tree(a: any, b: any)
	same(a, b)
	local left, right = children(a), children(b)
	assert(#left == #right, `{a:GetFullName()}: {#left} children became {#right}`)
	for i, child in left do same_tree(child, right[i]) end
end

if mode == "same" then
	local a, b = open(process.args[2]), open(process.args[3])
	local left, right = a:GetChildren(), b:GetChildren()
	assert(#left == #right, "not the same services")
	for i, child in left do same_tree(child, right[i]) end
	print(`same: {compared} objects, {values} values`)
elseif mode == "base" then
	local full = process.args[2] == "full"
	local game = roblox.Instance.new("DataModel")
	local function new(class: string, name: string, parent: any)
		local item = roblox.Instance.new(class)
		if full then
			-- Roblox Studio writes every property of every object.
			local filled = item :: any
			for key, value in database:FindClass(class).DefaultProperties do
				pcall(function() filled[key] = value end)
			end
			for _, key in properties(class) do
				local found, value = pcall(function() return filled[key] end)
				if found and typeof(value) == "EnumItem" then pcall(function() filled[key] = value end) end
			end
		end
		item.Name = name
		-- Lune gives two roundings of the usual size, 1.2 and 1.199997.
		if item:IsA("BasePart") then (item :: any).Size = roblox.Vector3.new(4, 1, 2) end
		item.Parent = parent
		return item :: any
	end
	local workspace = game:GetService("Workspace")
	local storage = game:GetService("ReplicatedStorage")
	local wall = new("Part", "Wall", workspace)
	wall.Material = roblox.Enum.Material.Brick
	wall.Color = roblox.Color3.fromRGB(9, 200, 30)
	wall.Size = roblox.Vector3.new(7, 8, 9)
	new("Part", "Old", new("Folder", "Arena", workspace))
	new("SpawnLocation", "Home", workspace)
	new("Seat", "Bench", workspace)
	local pointer = new("ObjectValue", "Pointer", workspace)
	pointer.Value = wall
	new("Sound", "Music", game:GetService("SoundService"))
	new("ModuleScript", "Library", storage).Source = "return 1"
	new("Script", "Main", game:GetService("ServerScriptService")).Source = "print('old')"
	local player = game:GetService("StarterPlayer")
	new("LocalScript", "Camera", new("StarterPlayerScripts", "StarterPlayerScripts", player)).Source = "print('camera')"
	new("StarterCharacterScripts", "StarterCharacterScripts", player)
	local screen = new("ScreenGui", "Shop", game:GetService("StarterGui"))
	for _, class in { "Frame", "TextLabel", "TextButton", "ImageLabel", "ImageButton", "ScrollingFrame" } do
		local item = new(class, class, screen)
		for _, inside in { "UICorner", "UIStroke", "UIGradient", "UIListLayout", "UIPadding" } do new(inside, inside, item) end
	end
	fs.writeFile(process.args[3], roblox.serializePlace(game))
elseif mode == "graft" then
	local base, xml, out = open(process.args[2]), open(process.args[3]), open(process.args[4])
	local paths = {}
	for _, line in string.split(fs.readFile(process.args[5]), "\n") do if line ~= "" then table.insert(paths, line) end end
	local added = 0
	local function service(old: any, new: any, here: any)
		-- What the XML adds comes last. It hides old objects of that name and class.
		local fresh, inner = {}, {}
		for _, child in (if new then children(new) else {}) do
			if child.ClassName == "StarterPlayerScripts" then inner[child.ClassName] = child else table.insert(fresh, child) end
		end
		local expected = {}
		for _, child in children(old) do
			local hidden = false
			for _, item in fresh do hidden = hidden or (item.Name == child.Name and item.ClassName == child.ClassName) end
			if not hidden then table.insert(expected, child) end
		end
		local kept = #expected
		for _, child in fresh do table.insert(expected, child) end
		local found = children(here)
		assert(#found == #expected, `{old.Name}: {#found} children, expected {#expected}`)
		for i, child in expected do
			if i <= kept and string.find(child.ClassName, "^Starter%a+Scripts$") then
				service(child, inner[child.ClassName], found[i])
			else
				same_tree(child, found[i])
			end
			if i > kept then
				added += 1
				local path = string.gsub(found[i]:GetFullName(), "%.", "/")
				assert(table.find(paths, path), `{path} is not announced`)
			end
		end
	end
	for _, old in base:GetChildren() do
		local new, here = xml:FindFirstChildOfClass(old.ClassName), out:FindFirstChildOfClass(old.ClassName)
		assert(here, `{old.Name} disappeared`)
		same(old, here)
		service(old, new, here)
	end
	assert(#base:GetChildren() == #out:GetChildren(), "services appeared")
	assert(added == #paths and added > 0, `{#paths} paths announced for {added} objects`)
	print(`graft: {added} added, {compared} objects and {values} values compared`)
else
	error("unknown mode")
end
