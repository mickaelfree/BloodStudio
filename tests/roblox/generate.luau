--!native
-- SPDX-License-Identifier: GPL-3.0-only
-- Realistic games for the round-trip tests, always the same bytes.
-- Lune writes them, then format.luau repacks some the way Roblox does.
-- Usage: lune run generate --out DIR
local fs = require("@lune/fs")
local process = require("@lune/process")
local roblox = require("@lune/roblox")
local format = require("./format")

local Enum: any = roblox.Enum
local V3, CF, C3 = roblox.Vector3.new, roblox.CFrame.new, roblox.Color3.fromRGB
local generate = {}

-- Small repeatable random generator (Park-Miller).
local function dice(seed: number)
	local state = seed
	return function(low: number, high: number): number
		state = state * 48271 % 2147483647
		return low + state % (high - low + 1)
	end
end

local function make(class: string, name: string?, parent: any, props: { [string]: any }?): any
	local object: any = roblox.Instance.new(class)
	if name then object.Name = name end
	-- Alphabetical, so the order never depends on a hash table.
	local keys = {}
	for key in props or {} do table.insert(keys, key) end
	table.sort(keys)
	for _, key in keys do object[key] = (props :: any)[key] end
	object.Parent = parent
	return object
end

local function noise(roll: any, size: number): string
	local out = table.create(size // 4)
	for i = 1, size // 4 do out[i] = string.pack("<I4", roll(0, 2147480000)) end
	return table.concat(out)
end

local function game_(): (any, (string) -> any)
	local place: any = roblox.Instance.new("DataModel")
	for _, service in { "Workspace", "Lighting", "ReplicatedStorage", "ServerScriptService", "ServerStorage", "StarterGui", "StarterPack", "StarterPlayer", "SoundService", "Teams" } do
		place:GetService(service)
	end
	return place, function(name) return place:GetService(name) end
end

local ACCENTS = "-- Été à la plage : « où est l'œuf ? » 日本語 🎮\n"
local function code(roll: any, lines: number): string
	local out = { ACCENTS }
	for i = 1, lines do
		out[i + 1] = string.format("local value%d = math.sin(%d) * %d -- étape %d\n", i, roll(1, 99999), roll(1, 999), i)
	end
	return table.concat(out)
end

------------------------------------------------------------------- the games

-- A small obby: what most first games look like.
function generate.Obby(): string
	local place, service = game_()
	local roll = dice(11)
	local map = make("Folder", "Map", service("Workspace"))
	for i = 1, 40 do
		make("Part", "Step", map, {
			Anchored = true, CFrame = CF(i * 8, roll(0, 30), roll(-9, 9)), Size = V3(4, 1, 4 + i / 8),
			Color = C3(roll(0, 255), roll(0, 255), roll(0, 255)), Material = Enum.Material.Neon, Transparency = i % 4 / 8,
		})
	end
	make("Part", "Door", map, { Anchored = true, CFrame = roblox.CFrame.Angles(0.3, 1.1, -2) + V3(1, 2, 3), Size = V3(4, 8, 1) })
	make("Part", "OldWall", map, { Size = V3(20, 10, 1) })
	make("Model", "Chair", map)
	make("Folder", "Furniture", service("Workspace"))
	make("SpawnLocation", "Start", map, { Anchored = true, Size = V3(12, 1, 12) })
	make("Script", "Main", service("ServerScriptService"), { Source = code(roll, 30) })
	make("ModuleScript", "Rules", service("ReplicatedStorage"), { Source = "return { lives = 3 }\n" })
	make("LocalScript", "Camera", service("StarterPlayer"), { Source = "print('caméra')\n" })
	return roblox.serializePlace(place)
end

-- Nested models, joints, links to other objects, tags, attributes, hard names.
function generate.City(): string
	local place, service = game_()
	local roll = dice(22)
	local workspace = service("Workspace")
	local town = make("Model", "Town", workspace)
	local links = make("Folder", "Links", service("ReplicatedStorage"))
	local before: any = nil
	for i = 1, 60 do
		local house = make("Model", "House", town, { WorldPivotData = CF(i * 40, 0, 0) })
		local inner = house
		for depth = 1, i % 7 do inner = make("Model", "Floor " .. depth, inner) end
		local wall = make("Part", "Wall", inner, { Size = V3(10, 10, 1), CFrame = CF(i * 40, roll(1, 90), 0) })
		local roof = make("WedgePart", "Roof", inner, { Size = V3(10, 3, 5), CFrame = CF(i * 40, 12, roll(0, 9)) })
		house.PrimaryPart = wall
		make("WeldConstraint", "Weld", wall, { Part0 = wall, Part1 = roof })
		local a = make("Attachment", "A", wall, { CFrame = CF(0, 1, 0) })
		local b = make("Attachment", "B", roof, { CFrame = CF(0, -1, 0) * roblox.CFrame.Angles(0, i / 9, 0) })
		make("HingeConstraint", "Hinge", inner, { Attachment0 = a, Attachment1 = b, LimitsEnabled = i % 2 == 0 })
		make("RodConstraint", "Rod", inner, { Attachment0 = b, Attachment1 = a, Length = i / 3 })
		-- Links that go forward, backward, to a parent and to nothing.
		make("ObjectValue", "Owner", links, { Value = if i % 5 == 0 then nil else (before or town) })
		house:SetAttribute("Price", roll(10, 9999) / 7)
		house:SetAttribute("Été", "déjà vu")
		house:SetAttribute("Corner", V3(i, 2, 3))
		house:SetAttribute("Open", i % 2 == 0)
		house:AddTag("House")
		if i % 3 == 0 then house:AddTag("À vendre") end
		wall.CustomPhysicalProperties = roblox.PhysicalProperties.new(i / 10, 0.3, 0.5, 1, 1)
		before = roof
	end
	local odd = make("Folder", "Odd", workspace)
	for _, name in { "a/b", "a[2]", "a", "a", "a", "100%", "%2F", "..", ".", "CON", "aux.txt", " espace ", "tab\there", "ligne\nneuve", "\"quote\"", "éà", "e\u{301}", "🎮", "日本語", "back\\slash", "~", "#hash", "-dash", "A", "x:y*?<>|", "nul", string.rep("long", 60) } do
		make("Folder", name, odd)
		make("IntValue", name, odd, { Value = #name })
	end
	return roblox.serializePlace(place)
end

-- Screens, sounds, animations and visual effects.
function generate.Interface(): string
	local place, service = game_()
	local roll = dice(33)
	local UD2, UD = roblox.UDim2.new, roblox.UDim.new
	for screen = 1, 12 do
		local gui = make("ScreenGui", "Écran " .. screen, service("StarterGui"), { ResetOnSpawn = screen % 2 == 0, DisplayOrder = screen })
		for row = 1, 8 do
			local frame = make("Frame", "Row", gui, { Position = UD2(0.1 * row, -row, 0, row * 7), Size = UD2(1, 0, 0.125, 0), BackgroundColor3 = C3(roll(0, 255), 9, 9), BorderSizePixel = 0, ZIndex = row })
			make("UICorner", nil, frame, { CornerRadius = UD(0.25, row) })
			make("TextLabel", "Title", frame, { Text = "Niveau " .. row .. "\n« déjà »", TextSize = 14 + row, FontFace = roblox.Font.new("rbxasset://fonts/families/GothamSSm.json", Enum.FontWeight.Bold), TextXAlignment = Enum.TextXAlignment.Left })
			make("ImageButton", "Buy", frame, { Image = "rbxassetid://" .. roll(1000, 999999), SliceCenter = roblox.Rect.new(1, 2, 30, 40), ImageRectSize = roblox.Vector2.new(64, 32.5) })
			make("UIGradient", nil, frame, {
				Color = roblox.ColorSequence.new({ roblox.ColorSequenceKeypoint.new(0, C3(255, 0, 0)), roblox.ColorSequenceKeypoint.new(row / 10, C3(0, 200, 9)), roblox.ColorSequenceKeypoint.new(1, C3(1, 2, 3)) }),
				Transparency = roblox.NumberSequence.new({ roblox.NumberSequenceKeypoint.new(0, 0), roblox.NumberSequenceKeypoint.new(0.5, 0.25, 0.125), roblox.NumberSequenceKeypoint.new(1, 1) }),
			})
		end
	end
	for i = 1, 20 do
		make("Sound", "Song " .. i, service("SoundService"), { SoundId = "rbxassetid://" .. i, Volume = i / 20, Looped = i % 2 == 0, PlaybackSpeed = 1 / i })
		make("ParticleEmitter", "Sparks", make("Attachment", "Spot", make("Part", "Lamp", service("Workspace"))), {
			Lifetime = roblox.NumberRange.new(i / 9, i), Rate = i * 3, Size = roblox.NumberSequence.new(i / 7), SpreadAngle = roblox.Vector2.new(i, -i),
		})
	end
	make("Team", "Rouges", service("Teams"), { TeamColor = roblox.BrickColor.new("Bright red") })
	return roblox.serializePlace(place)
end

-- Terrain, meshes, unions: large opaque data and shared strings.
function generate.Island(): string
	local place, service = game_()
	local roll = dice(44)
	local workspace = service("Workspace")
	make("Terrain", nil, workspace, { SmoothGrid = "\1\5" .. noise(roll, 300000), PhysicsGrid = "\2\3" .. string.rep("\0", 5000), WaterWaveSize = 0.15, WaterColor = C3(12, 84, 92) })
	local shapes = {}
	for i = 1, 6 do shapes[i] = noise(roll, 64 * i * i) end
	for i = 1, 90 do
		make("MeshPart", "Rock", workspace, { PhysicalConfigData = shapes[i % 6 + 1], Size = V3(i, i / 2, 3), MeshId = "rbxassetid://" .. i % 9, TextureID = if i % 2 == 0 then "" else "rbxassetid://7" })
	end
	for i = 1, 4 do
		make("UnionOperation", "Arch", workspace, { MeshData2 = shapes[i], ChildData2 = shapes[i + 1], PhysicalConfigData = shapes[6], AssetId = "" })
	end
	return roblox.serializePlace(place)
end

-- Code of every kind: long, empty, accented, Windows lines, inside other scripts.
function generate.Scripts(): string
	local place, service = game_()
	local roll = dice(55)
	local server = service("ServerScriptService")
	local shared = service("ReplicatedStorage")
	make("Script", "Main", server, { Source = code(roll, 9000) })
	make("Script", "Empty", server, { Source = "" })
	make("Script", "Windows", server, { Source = "print(1)\r\nprint(2)\r\n" })
	make("Script", "NoFinalLine", server, { Source = "print('fin')" })
	make("Script", "Mark", server, { Source = "\u{FEFF}print('BOM')\n" })
	make("Script", "Zero", server, { Source = "-- \0 \x7f \x1b\n" })
	make("Script", "Client", server, { Source = "print('client')\n", RunContext = Enum.RunContext.Client })
	make("Script", "Off", server, { Source = "print('off')\n", Disabled = true })
	for i = 1, 3 do make("Script", "Twin", server, { Source = "return " .. i .. "\n" }) end
	make("ModuleScript", "Twin", server, { Source = "return 'module'\n" })
	make("LocalScript", "Twin", server, { Source = "return 'local'\n" })
	-- Two different names that could collide on a disk.
	make("ModuleScript", "Case", shared, { Source = "return 'upper'\n" })
	make("ModuleScript", "case", shared, { Source = "return 'lower'\n" })
	make("ModuleScript", "Twin[2]", server, { Source = "return 'bracket'\n" })
	make("ModuleScript", "a/b", shared, { Source = "return 'slash'\n" })
	make("ModuleScript", "..", shared, { Source = "return 'dots'\n" })
	make("ModuleScript", "x.server", shared, { Source = "return 'suffix'\n" })
	make("Script", "init", shared, { Source = "print('init')\n" })
	make("ModuleScript", "日本語 é", shared, { Source = "return 'unicode'\n" })
	make("ModuleScript", string.rep("Interminable", 30), shared, { Source = "return 'long'\n" })
	local parent: any = make("ModuleScript", "Library", shared, { Source = "return {}\n" })
	for i = 1, 6 do parent = make("ModuleScript", "Level" .. i, parent, { Source = "return require(script.Parent) -- " .. i .. "\n" }) end
	make("Folder", "Data", parent)
	for i = 1, 150 do
		make("ModuleScript", "Item" .. i, shared:FindFirstChild("Library"), { Source = code(roll, i % 40) })
	end
	local model = make("Model", "Door", make("Folder", "Doors", service("Workspace")))
	make("Script", "Open", make("Part", "Handle", model), { Source = "print('ouvert')\n" })
	make("LocalScript", "Shop", make("ScreenGui", "Shop", service("StarterGui")), { Source = code(roll, 200) })
	return roblox.serializePlace(place)
end

-- 50 000 objects.
function generate.Huge(): string
	local place, service = game_()
	local roll = dice(66)
	local workspace = service("Workspace")
	local size, color = V3(4, 1, 2), C3(90, 200, 30)
	for block = 1, 250 do
		local model = make("Model", "Block" .. block, workspace)
		for i = 1, 180 do
			local part: any = roblox.Instance.new("Part")
			part.Name = "Brick"
			part.Size = size
			part.CFrame = CF(block * 9, roll(0, 5000) / 8, i * 5)
			part.Color = color
			part.Parent = model
		end
		for i = 1, 19 do make("StringValue", "Note" .. i, model, { Value = "bloc " .. block .. " numéro " .. i }) end
	end
	make("Script", "Main", service("ServerScriptService"), { Source = code(roll, 50) })
	return roblox.serializePlace(place)
end

-- What a future Roblox could store: unknown column types and chunks, a
-- signature, invalid UTF-8, and all three ways of packing in one file.
function generate.Future(): string
	local chunks, classes, objects = format.chunks(generate.Obby())
	local out = {}
	local packings = { "zstd", "lz4", "raw" }
	for i, chunk in chunks do
		local last = chunk.name == "END\0"
		if not last then chunk.packing = packings[i % 3 + 1] end
		if last then
			table.insert(out, { name = "SIGN", data = string.pack("<I4I4", 1, 1) .. string.rep("s", 64), packing = "raw", reserved = 0 })
			table.insert(out, { name = "NEW1", data = "not known yet\0\255", packing = "lz4", reserved = 0 })
		end
		if chunk.name == "PRNT" then
			-- Added after the known columns, as Roblox orders INST, PROP, PRNT.
			for _, class in { "Part", "Script", "ModuleScript" } do
				local id, count = generate.class(chunks, class)
				table.insert(out, { name = "PROP", data = string.pack("<I4s4B", id, "FutureThing", 0x7E) .. string.rep("\1\2\3", count), packing = "zstd", reserved = 0 })
			end
		end
		table.insert(out, chunk)
	end
	return format.pack(out, classes, objects)
end

-- Bytes that Lune refuses to write: names and code that are not UTF-8.
function generate.Latin(): string
	local chunks, classes, objects = format.chunks(generate.Obby())
	for _, chunk in chunks do
		if chunk.name ~= "END\0" then
			-- Same lengths, so nothing else moves. "é" and "à" stay two bytes.
			chunk.data = string.gsub(chunk.data, "é", "\xe9\xff")
			chunk.data = string.gsub(chunk.data, "OldWall", "OldW\xe9ll")
			chunk.packing = "zstd"
		end
	end
	return format.pack(chunks, classes, objects)
end

-- The City as today's Roblox saves it.
function generate.Modern(): string
	local chunks, classes, objects = format.chunks(generate.City())
	for _, chunk in chunks do
		if chunk.name ~= "END\0" then chunk.packing = "zstd" end
	end
	return format.pack(chunks, classes, objects)
end

-- Class number and number of objects of a class.
function generate.class(chunks: { format.Chunk }, name: string): (number, number)
	for _, chunk in chunks do
		if chunk.name == "INST" then
			local id, class, _, count = string.unpack("<I4s4BI4", chunk.data)
			if class == name then return id, count end
		end
	end
	error("no class " .. name)
end

generate.names = { "Obby", "City", "Interface", "Island", "Scripts", "Future", "Latin", "Modern", "Huge" }

function generate.write(folder: string)
	fs.writeDir(folder)
	for _, name in generate.names do fs.writeFile(folder .. "/" .. name .. ".rbxl", (generate :: any)[name]()) end
end

if process.args[1] == "--out" then generate.write(process.args[2]) end
return generate
