-- SPDX-License-Identifier: GPL-3.0-only
-- docs/ROBLOX.md, played with the real studio command and a fake Roblox.
-- Usage: lune run scenarios STUDIO GAMES WORK ROOT
local fs = require("@lune/fs")
local process = require("@lune/process")
local roblox = require("@lune/roblox")
local format = require("./format")
local compare = require("./compare")
local generate = require("./generate")
local h = require("./harness")
local resave = require("./resave")

local scenario = h.scenario
local SCRIPTS = { Script = ".server.luau", LocalScript = ".client.luau", ModuleScript = ".luau" }
local FIXTURES = process.args[5]

----------------------------------------------------------- nothing changes

-- Import, look at the folder, rebuild: same bytes.
local function lossless(name: string, data: string)
	local root = h.import(name, data)
	local result = h.build(root)
	assert(result == data, `{name}: rebuilt bytes differ`)
	assert(h.read(root, "base/Place.rbxl") == data, name .. ": base/Place.rbxl is not the original")
	assert(string.find(h.read(root, "studio.game"), "^name " .. name), name .. ": studio.game")
	local file = format.read(data)
	local paths, order = format.paths(file)
	local lines = {}
	for i, node in order do lines[i] = paths[node] .. "\t" .. node.class end
	local tree = string.gsub(h.read(root, "tree.txt"), "\n$", "")
	if tree ~= table.concat(lines, "\n") then
		local got = string.split(tree, "\n")
		for i = 1, math.max(#got, #lines) do
			if got[i] ~= lines[i] then error(`{name}: tree.txt line {i}: '{got[i]}' instead of '{lines[i]}'`, 0) end
		end
	end
	-- Each script is one file with exactly its bytes and the right ending.
	local waiting: { [string]: number } = {}
	local count = 0
	for _, node in file.nodes do
		if SCRIPTS[node.class] then
			local key = SCRIPTS[node.class] .. "\0" .. tostring(format.get(node, "Source") or "")
			waiting[key] = (waiting[key] or 0) + 1
			count += 1
		end
	end
	local folded: { [string]: string } = {}
	for path, text in h.files(root, "src") do
		local ending = string.match(path, "%.server%.luau$") or string.match(path, "%.client%.luau$") or ".luau"
		local key = ending .. "\0" .. text
		assert((waiting[key] or 0) > 0, `{name}: {path} is not the code of a script`)
		waiting[key] -= 1
		count -= 1
		assert(#path < 260 and not string.find(path, "/%.%.?/") and not string.find(path, "[%c\\:*?\"<>|]"), `{name}: unsafe file name {path}`)
		local lower = string.lower(path)
		assert(not folded[lower], `{name}: {path} and {folded[lower]} are the same file on Windows`)
		folded[lower] = path
	end
	assert(count == 0, `{name}: {count} scripts have no file`)
end

for _, name in generate.names do
	scenario("same bytes: " .. name, function() lossless(name, h.game(name)) end)
end
scenario("same bytes: 60 files of rbx-test-files", function()
	local files = fs.readDir(FIXTURES)
	assert(#files == 60, "60 files expected")
	table.sort(files)
	local problems = {}
	for _, file in files do
		local ok, message = pcall(lossless, (string.gsub(string.gsub(file, "%.rbx.$", ""), "%-", "_")), fs.readFile(FIXTURES .. "/" .. file))
		if not ok then table.insert(problems, file .. ": " .. string.sub(tostring(message), 1, 300)) end
	end
	assert(#problems == 0, table.concat(problems, "\n    "))
end)
scenario("import never overwrites a folder", function()
	local root = h.import("Obby")
	h.write(root, "src/ServerScriptService/Main.server.luau", "-- mine\n")
	h.refused({ "import", root .. ".source.rbxl", root })
	assert(h.read(root, "src/ServerScriptService/Main.server.luau") == "-- mine\n", "local work was lost")
end)

----------------------------------------------------------------- scripts

local NEW_CODE = "-- modifié : « ça marche ! » 🎮\r\nprint('é')\n\tlocal x = [[%s]]"
for _, name in { "Obby", "Scripts", "Future", "Latin", "Modern", "Huge" } do
	scenario("change one script: " .. name, function()
		local data = h.game(name)
		local service, script, class = "ServerScriptService", "Main", "Script"
		if name == "Modern" then
			-- No script yet: the first one of the game.
			local root = h.import(name)
			h.write(root, "src/ServerScriptService/Main.server.luau", NEW_CODE)
			h.expect(data, h.build(root), { { "add", service, class, script }, { "set", service .. "/" .. script, "Source", "string", NEW_CODE } })
			return
		end
		local root = h.import(name)
		h.write(root, "src/ServerScriptService/Main.server.luau", NEW_CODE)
		local result, answer = h.build(root)
		h.expect(data, result, { { "set", service .. "/" .. script, "Source", "string", NEW_CODE } })
		assert(string.find(answer.text, "ServerScriptService/Main", 1, true), "the change is not listed: " .. answer.text)
		assert(h.build(root) == result, "two builds give different bytes")
		-- Putting the old code back gives the original bytes back.
		local before = format.read(data)
		local _, _, find = format.paths(before)
		h.write(root, "src/ServerScriptService/Main.server.luau", format.get(find["ServerScriptService/Main"], "Source"))
		assert(h.build(root) == data, "undoing the change does not give the original bytes")
	end)
end
scenario("scripts: the right twin, inside a script, empty, long", function()
	local data = h.game("Scripts")
	local root = h.import("Scripts")
	local long = string.rep("-- é " .. string.rep("x", 200) .. "\n", 12000)
	h.write(root, "src/ServerScriptService/Twin[2].server.luau", "return 'second'\n")
	h.write(root, "src/ReplicatedStorage/Library/Level1.luau", long)
	h.write(root, "src/ServerScriptService/Windows.server.luau", "")
	h.write(root, "src/ServerScriptService/Client.server.luau", "print('RunContext stays')\n")
	h.expect(data, h.build(root), {
		{ "set", "ServerScriptService/Twin[2]", "Source", "string", "return 'second'\n" },
		{ "set", "ReplicatedStorage/Library/Level1", "Source", "string", long },
		{ "set", "ServerScriptService/Windows", "Source", "string", "" },
		{ "set", "ServerScriptService/Client", "Source", "string", "print('RunContext stays')\n" },
	})
end)
scenario("scripts: new files, missing folders, deleted files", function()
	local data = h.game("Obby")
	local root = h.import("Obby")
	fs.removeFile(root .. "/src/ReplicatedStorage/Rules.luau")
	h.write(root, "src/ServerScriptService/Combat/Épée/Damage.luau", "return 10\n")
	h.write(root, "src/ServerScriptService/Combat/Start.server.luau", "print('go')\n")
	h.write(root, "src/ServerScriptService/Main/Helper.luau", "return 'inside Main'\n")
	h.write(root, "src/StarterGui/Hud.client.luau", "print('hud')\n")
	local at = "ServerScriptService"
	h.expect(data, h.build(root), {
		{ "remove", "ReplicatedStorage/Rules" },
		{ "add", at, "Folder", "Combat" }, { "add", at .. "/Combat", "Folder", "Épée" },
		{ "add", at .. "/Combat/Épée", "ModuleScript", "Damage" }, { "set", at .. "/Combat/Épée/Damage", "Source", "string", "return 10\n" },
		{ "add", at .. "/Combat", "Script", "Start" }, { "set", at .. "/Combat/Start", "Source", "string", "print('go')\n" },
		{ "add", at .. "/Main", "ModuleScript", "Helper" }, { "set", at .. "/Main/Helper", "Source", "string", "return 'inside Main'\n" },
		{ "add", "StarterGui", "LocalScript", "Hud" }, { "set", "StarterGui/Hud", "Source", "string", "print('hud')\n" },
	})
end)

scenario("scripts: every file reaches its own script", function()
	for _, name in { "Scripts", "Latin" } do
		local data = h.game(name)
		local root = h.import(name)
		for path, text in h.files(root, "src") do h.write(root, path, text .. "\n-- vu") end
		local before = format.read(data)
		local paths = format.paths(before)
		local changes = {}
		for node, path in paths do
			if SCRIPTS[node.class] then table.insert(changes, { "set", path, "Source", "string", format.get(node, "Source") .. "\n-- vu" }) end
		end
		h.expect(data, h.build(root), changes)
	end
end)

-------------------------------------------------------------- properties

-- Lines of a .edit file, and what they must change.
local function edits(name: string, lines: { string }, changes: any): string
	local root = h.import(name)
	h.write(root, "changes/test.edit", table.concat(lines, "\n") .. "\n")
	local result = h.build(root)
	h.expect(h.game(name), result, changes)
	return result
end
local DOOR = "Workspace/Map/Door"
scenario("change stored properties", function()
	edits("Obby", {
		"# un commentaire", "",
		"set Workspace/Map/Door Transparency 0.5",
		"set Workspace/Map/Door size 4 8 1.5",
		"set Workspace/Map/Door Material:Enum 256",
		"set Workspace/Map/Door CFrame 1 2.5 -3 0 0 1 0 1 0 -1 0 0",
		"set Workspace/Map/Door Anchored false",
		"set Workspace/Map/Step[3] Color3uint8 #0A0BFF",
	}, {
		{ "set", DOOR, "Transparency", "float32", "0.5" }, { "set", DOOR, "size", "Vector3", "4 8 1.5" },
		{ "set", DOOR, "Material", "Enum", "256" }, { "set", DOOR, "CFrame", "CFrame", "1 2.5 -3 0 0 1 0 1 0 -1 0 0" },
		{ "set", DOOR, "Anchored", "bool", "false" }, { "set", "Workspace/Map/Step[3]", "Color3uint8", "Color3uint8", "#0A0BFF" },
	})
end)
scenario("Size reaches the stored size", function()
	local result = edits("Obby", { "set Workspace/Map/Door Size 4 8 1.5", "set Workspace/Map/Door Color3uint8 #0A0BFF" }, {
		{ "set", DOOR, "size", "Vector3", "4 8 1.5" }, { "set", DOOR, "Color3uint8", "Color3uint8", "#0A0BFF" },
	})
	local door: any = roblox.deserializePlace(result):FindFirstChild("Workspace").Map.Door
	assert(door.Size == roblox.Vector3.new(4, 8, 1.5), "Lune reads another Size")
end)
scenario("a property nobody had: the others keep their default, or it is refused", function()
	for _, case in { { "CanCollide", "bool", "false" }, { "Reflectance", "float32", "0.25" }, { "CastShadow", "bool", "false" } } do
		local root = h.import("Obby")
		h.write(root, "changes/test.edit", `set {DOOR} {case[1]}:{case[2]} {case[3]}\n`)
		local answer = h.studio({ "build", root })
		if answer.ok then
			h.expect(h.game("Obby"), h.read(root, "build/Obby.rbxl"), { { "set", DOOR, case[1], case[2], case[3] } })
		else
			assert(answer.code == 2 and string.find(answer.text, case[1], 1, true), answer.text)
		end
	end
end)
-- Files saved by Roblox Studio store every property, so all of this must work.
scenario("change a place saved by Roblox Studio", function()
	for _, name in { "baseplate-566", "baseplate-727-with-tags", "baseplate-751" } do
		local data = fs.readFile(`{FIXTURES}/{name}.rbxl`)
		local root = h.import("Studio", data)
		local base = "Workspace/Baseplate"
		h.write(root, "changes/a.edit", table.concat({
			`set {base} CanCollide false`, `set {base} Size 100 2 100`, `set {base} Material 512`, `set {base} Color3uint8 #112233`,
			`set {base} Name Sol`, `add Workspace Folder Map`, `move Workspace/Sol Workspace/Map`,
		}, "\n") .. "\n")
		h.write(root, "src/ServerScriptService/Main.server.luau", "print('é')\n")
		h.expect(data, h.build(root), {
			{ "add", "ServerScriptService", "Script", "Main" }, { "set", "ServerScriptService/Main", "Source", "string", "print('é')\n" },
			{ "set", base, "CanCollide", "bool", "false" }, { "set", base, "size", "Vector3", "100 2 100" },
			{ "set", base, "Material", "Enum", "512" }, { "set", base, "Color3uint8", "Color3uint8", "#112233" },
			{ "rename", base, "Sol" }, { "add", "Workspace", "Folder", "Map" }, { "move", "Workspace/Sol", "Workspace/Map" },
		})
	end
end)
scenario("a new object is not a copy of its neighbour", function()
	local data = fs.readFile(FIXTURES .. "/baseplate-751.rbxl")
	local root = h.import("Studio", data)
	h.write(root, "changes/a.edit", "add Workspace Part Lamp\n")
	h.expect(data, h.build(root), { { "add", "Workspace", "Part", "Lamp" } })
end)
scenario("change screens: text, UDim2, Color3, accents in paths", function()
	local row = "StarterGui/Écran 1/Row[2]"
	edits("Interface", {
		`set "{row}/Title" Text Prêt ?\\n\\tOui \\\\ non\\x21`,
		`set "{row}/Title" TextSize 21.5`,
		`set "{row}" Position 0.5 10 0.25 -4`,
		`set "{row}" BackgroundColor3 0.5 0.25 1`,
		`set "{row}" ZIndex -7`,
		`set "SoundService/Song 3" Volume 0.1`,
	}, {
		{ "set", row .. "/Title", "Text", "string", "Prêt ?\n\tOui \\ non!" }, { "set", row .. "/Title", "TextSize", "float32", "21.5" },
		{ "set", row, "Position", "UDim2", "0.5 10 0.25 -4" }, { "set", row, "BackgroundColor3", "Color3", "0.5 0.25 1" },
		{ "set", row, "ZIndex", "int32", "-7" }, { "set", "SoundService/Song 3", "Volume", "float32", "0.1" },
	})
end)
scenario("sequences, fonts and pictures", function()
	local row = "StarterGui/Écran 1/Row"
	edits("Interface", {
		`set "{row}/UIGradient" Color 0 1 0 0 0 0.5 0 1 0 0 1 0 0 1 0`,
		`set "{row}/UIGradient" Transparency 0 0 0 1 0.5 0.25`,
		`set "{row}/Title" FontFace 400 1 rbxasset://fonts/families/Arial.json`,
		`set "{row}/Title" TextXAlignment 2`,
		"set Workspace/Lamp/Spot/Sparks Lifetime 1.5 2",
		`set "{row}/UICorner" TopLeftRadius 0.5 3`,
		`set "{row}/Buy" SliceCenter 4 5 6 7.5`,
	}, {
		{ "set", row .. "/UIGradient", "Color", "ColorSequence", "3: 0 1 0 0 0 0.5 0 1 0 0 1 0 0 1 0" },
		{ "set", row .. "/UIGradient", "Transparency", "NumberSequence", "2: 0 0 0 1 0.5 0.25" },
		{ "set", row .. "/Title", "FontFace", "Font", "rbxasset://fonts/families/Arial.json|400|1|" },
		{ "set", row .. "/Title", "TextXAlignment", "Enum", "2" },
		{ "set", "Workspace/Lamp/Spot/Sparks", "Lifetime", "NumberRange", "1.5 2" },
		{ "set", row .. "/UICorner", "TopLeftRadius", "UDim", "0.5 3" },
		{ "set", row .. "/Buy", "SliceCenter", "Rect", "4 5 6 7.5" },
	})
end)
scenario("a .edit file from Windows, without a last line end", function()
	local root = h.import("Obby")
	h.write(root, "changes/b.edit", "set Workspace/Map/Door Transparency 0.25")
	h.write(root, "changes/a.edit", "# é\r\nset Workspace/Map/Door Transparency 0.5\r\nset Workspace/Map/Door Anchored false\r\n")
	h.expect(h.game("Obby"), h.build(root), {
		{ "set", DOOR, "Transparency", "float32", "0.25" }, { "set", DOOR, "Anchored", "bool", "false" },
	})
end)
scenario("change links and large whole numbers", function()
	local wall = "Workspace/Town/House[2]/Floor 1/Floor 2/Wall"
	edits("City", {
		`set Workspace/Town/House PrimaryPart "{wall}"`,
		"set ReplicatedStorage/Links/Owner[2] Value nil",
		`set "Workspace/Odd/a%2Fb[2]" Value 9007199254740993`,
	}, {
		{ "set", "Workspace/Town/House", "PrimaryPart", "Ref", wall },
		{ "set", "ReplicatedStorage/Links/Owner[2]", "Value", "Ref", "nil" },
		{ "set", "Workspace/Odd/a%2Fb[2]", "Value", "int64", "0040000000000002" },
	})
end)

------------------------------------------------- add, move, remove, rename

scenario("add, move, remove, rename", function()
	edits("Obby", {
		"add Workspace/Map Part Lamp",
		"set Workspace/Map/Lamp Transparency 0.25",
		"remove Workspace/Map/OldWall",
		"move Workspace/Map/Chair Workspace/Furniture",
		"rename Workspace/Furniture/Chair Bench",
		'add Workspace Folder "My Map"',
		'add "Workspace/My Map" SpotLight Spot',
		"remove Workspace/Map/Step[2]",
		"set Workspace/Map/Step[2] Transparency 0.75",
	}, {
		{ "add", "Workspace/Map", "Part", "Lamp" }, { "set", "Workspace/Map/Lamp", "Transparency", "float32", "0.25" },
		{ "remove", "Workspace/Map/OldWall" }, { "move", "Workspace/Map/Chair", "Workspace/Furniture" },
		{ "rename", "Workspace/Furniture/Chair", "Bench" }, { "add", "Workspace", "Folder", "My Map" },
		{ "add", "Workspace/My Map", "SpotLight", "Spot" }, { "remove", "Workspace/Map/Step[2]" },
		{ "set", "Workspace/Map/Step[2]", "Transparency", "float32", "0.75" },
	})
end)
scenario("remove and move a building that others point to", function()
	edits("City", {
		"remove Workspace/Town/House[4]",
		"move Workspace/Town/House[9] ReplicatedStorage/Links",
		"rename Workspace/Town/House[2] \"Maison à vendre\"",
		"remove Workspace/Odd",
	}, {
		{ "remove", "Workspace/Town/House[4]" }, { "move", "Workspace/Town/House[9]", "ReplicatedStorage/Links" },
		{ "rename", "Workspace/Town/House[2]", "Maison à vendre" }, { "remove", "Workspace/Odd" },
	})
end)
scenario("shared data survives additions and removals", function()
	edits("Island", { "remove Workspace/Rock[2]", "add Workspace MeshPart Boulder", "rename Workspace/Arch Gate" }, {
		{ "remove", "Workspace/Rock[2]" }, { "add", "Workspace", "MeshPart", "Boulder" }, { "rename", "Workspace/Arch", "Gate" },
	})
end)
scenario("50 000 objects: add, move, remove", function()
	edits("Huge", { "remove Workspace/Block7", "move Workspace/Block9/Brick[5] Workspace/Block10", "add Workspace/Block250 Part Last" }, {
		{ "remove", "Workspace/Block7" }, { "move", "Workspace/Block9/Brick[5]", "Workspace/Block10" }, { "add", "Workspace/Block250", "Part", "Last" },
	})
end)
-- A column nobody can read: a right answer or a clear refusal, never a wrong file.
for _, case in {
	{ "add Workspace/Map Part Lamp", { "add", "Workspace/Map", "Part", "Lamp" } },
	{ "remove Workspace/Map/OldWall", { "remove", "Workspace/Map/OldWall" } },
	{ "rename Workspace/Map/OldWall Wall", { "rename", "Workspace/Map/OldWall", "Wall" } },
	{ "move Workspace/Map/OldWall Workspace", { "move", "Workspace/Map/OldWall", "Workspace" } },
} :: { any } do
	scenario("unknown column: " .. case[1], function()
		local root = h.import("Future")
		h.write(root, "changes/a.edit", case[1] .. "\n")
		local answer = h.studio({ "build", root })
		if not answer.ok then
			-- Renaming and moving do not touch the column at all.
			assert(string.find(case[1], "^add") or string.find(case[1], "^remove"), "refused for no reason: " .. answer.text)
			assert(answer.code == 2, answer.text)
			return
		end
		h.expect(h.game("Future"), h.read(root, "build/Future.rbxl"), { case[2] })
	end)
end

------------------------------------------------------------------ errors

scenario("mistakes give the file and the line", function()
	for _, line in {
		"set Workspace/Map/Nothing Transparency 1", "set Workspace/Map/Door Transparency lots", "set Workspace/Map/Door Size 1 2",
		"remove Workspace/Map/Step[99]", "move Workspace/Map Workspace/Map/Chair", "add Workspace/Nowhere Part P", "fly away",
		"set Workspace/Map/Door NoSuchProperty 5", 'rename "Workspace/Map/Door', "add Workspace", "set Workspace/Map/Door CanCollide:Nonsense 1",
		"set Workspace/Map/Door Anchored maybe", "remove Workspace", "set Workspace/Map/Door Transparency 1 2",
	} do
		local root = h.import("Obby")
		h.write(root, "changes/z.edit", "# ok\n\n" .. line .. "\n")
		local ok, message = pcall(h.refused, { "build", root }, 2, { "changes/z.edit", "3" })
		assert(ok, line .. ": " .. tostring(message))
		assert(not fs.isFile(root .. "/build/Obby.rbxl"), line .. ": a file was written")
	end
end)
scenario("a damaged base is refused by every command", function()
	local root = h.import("Obby")
	fs.writeFile(root .. "/base/Place.rbxl", string.sub(h.game("Obby"), 1, 2000))
	h.refused({ "build", root })
	local empty = h.folder("Empty")
	fs.writeFile(empty .. ".rbxl", "")
	h.refused({ "import", empty .. ".rbxl", empty })
	h.refused({ "import", empty .. ".missing", empty }, 1)
	assert(not fs.isDir(empty), "a folder was left behind")
end)

-------------------------------------------------------------- Blood code

-- The Blood sources of a new game, inside an existing game: everything that the
-- XML of `studio build` holds, and nothing else.
for _, place in { "baseplate-566", "baseplate-751" } do
scenario("add Blood code, maps and screens: " .. place, function()
	local new = h.folder("Demo")
	h.good({ "new", new })
	h.good({ "build", new })
	local data = fs.readFile(`{FIXTURES}/{place}.rbxl`)
	local root = h.import("Studio", data)
	local count = 0
	for _, part in { "code", "maps", "ui", "models" } do
		for path, text in h.files(new, part) do
			h.write(root, path, text)
			count += 1
		end
	end
	assert(count > 2, "the new game has no sources")
	h.write(root, "changes/a.edit", "rename Workspace/Baseplate Sol\n")
	local result, answer = h.build(root)
	assert(h.build(root) == result, "two builds give different bytes")
	-- Lune turns the XML into the binary form, read by our own reader.
	local wanted = format.read(roblox.serializePlace(roblox.deserializePlace(h.read(new, "build/Demo.rbxlx"))))
	local before, after = format.read(data), format.read(result)
	local wantedPaths, order = format.paths(wanted)
	local _, _, find = format.paths(after)
	local _, _, old = format.paths(before)
	-- Lune renames old properties (Font becomes FontFace) in both files alike.
	local _, _, seen = format.paths(format.read(roblox.serializePlace(roblox.deserializePlace(result))))
	local changes: any = { { "rename", "Workspace/Baseplate", "Sol" } }
	local added = 0
	for _, node in order do
		local path = wantedPaths[node]
		local found = find[path]
		-- An existing game keeps its own light.
		if string.match(path, "^Lighting/") and not old[path] then
			assert(not found, path .. ": the light of a new game went into an existing one")
			continue
		end
		assert(found and found.class == node.class, path .. ": missing in the game")
		if old[path] then continue end
		added += 1
		table.insert(changes, { "add", (string.match(path, "^(.*)/")), node.class, node.name })
		for name, column in node.group.columns do
			if column.kind == "Ref" or name == "Name" then continue end
			local value, kind = column.values[node.index], column.kind
			local got, gotKind = format.get(found, name)
			if got == nil then
				-- Lune fills whole columns; a default may stay out of the game.
				local known = format.get(seen[path], name)
				assert(value == known or (known == nil and value == compare.default(node.class, name)), `{path}.{name}: {value} is lost`)
			else
				assert(got == value and gotKind == kind, `{path}.{name}: '{string.sub(tostring(got), 1, 80)}' ({gotKind}) instead of '{string.sub(value, 1, 80)}' ({kind})`)
				table.insert(changes, { "set", path, name, kind, value })
			end
		end
	end
	assert(added > 5, "nothing was added: " .. answer.text)
	-- Other values of the new objects were checked just above; the old ones here.
	local expected = format.read(data)
	compare.apply(expected, changes)
	for _, node in expected.nodes do node.added = false end
	local list = compare.diff(expected, after)
	assert(#list == 0, "differences:\n    " .. table.concat(list, "\n    "))
end)
end
scenario("a mistake in Blood code stops the build", function()
	local root = h.import("Obby")
	h.write(root, "code/server/Broken.blood", "namespace broken\n\npub fn main() {\n    let x = \n}\n")
	h.refused({ "build", root }, 2, { "code/server/Broken.blood" })
end)

--------------------------------------------------------------- receive

-- A first pull, ready to work.
local function pulled(name: string, data: string?): (string, any)
	local cloud = h.cloud(data or h.game(name))
	local root = h.folder(name)
	h.good({ "pull", root, h.PLACE }, cloud.env)
	return root, cloud
end
local function online(name: string, change: (any) -> ()): string
	local place = roblox.deserializePlace(h.game(name))
	change(place)
	return roblox.serializePlace(place)
end
local MAIN, RULES = "src/ServerScriptService/Main.server.luau", "src/ReplicatedStorage/Rules.luau"

scenario("first pull, then nothing new", function()
	local root, cloud = pulled("Obby")
	assert(h.version(root) == 1, "version 1 expected in studio.game")
	assert(string.find(h.read(root, "studio.game"), "place 123456", 1, true), "place missing in studio.game")
	assert(h.build(root) == h.game("Obby"), "pull then build changed the game")
	h.write(root, MAIN, "-- local\n")
	h.good({ "pull", root }, cloud.env)
	assert(h.read(root, MAIN) == "-- local\n", "local work was lost")
end)
scenario("receive a new version without conflict", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- changé ici\n")
	h.write(root, "changes/a.edit", "set Workspace/Map/Door Transparency 0.5\nadd Workspace/Map Part Lamp\n")
	local new = online("Obby", function(p)
		p.ReplicatedStorage.Rules.Source = "return { lives = 99 }\n"
		p.Workspace.Map.OldWall.Transparency = 0.25
		p.StarterPlayer.Camera:Destroy()
		local extra: any = roblox.Instance.new("Script")
		extra.Name, extra.Source, extra.Parent = "Extra", "print('en ligne')\n", p.ServerScriptService
	end)
	cloud.edit(new)
	h.good({ "pull", root }, cloud.env)
	assert(h.version(root) == 2, "version 2 expected in studio.game")
	assert(h.read(root, "base/Place.rbxl") == new, "base is not the new version")
	assert(h.read(root, MAIN) == "-- changé ici\n", "local work was lost")
	assert(h.read(root, RULES) == "return { lives = 99 }\n", "the online change was not received")
	assert(h.read(root, "src/ServerScriptService/Extra.server.luau") == "print('en ligne')\n", "the online script was not received")
	assert(not fs.isFile(root .. "/src/StarterPlayer/Camera.client.luau"), "a script removed online is still here")
	assert(string.find(h.read(root, "tree.txt"), "ServerScriptService/Extra\tScript", 1, true), "tree.txt is old")
	h.expect(new, h.build(root), {
		{ "set", "ServerScriptService/Main", "Source", "string", "-- changé ici\n" },
		{ "set", "Workspace/Map/Door", "Transparency", "float32", "0.5" }, { "add", "Workspace/Map", "Part", "Lamp" },
	})
end)
scenario("conflicts: nothing is overwritten", function()
	local function conflict(name: string, prepare: (string) -> (), change: (any) -> (), word: string)
		local root, cloud = pulled("Obby")
		prepare(root)
		local before = h.files(root, "src")
		local edit, base, info = h.files(root, "changes"), h.read(root, "base/Place.rbxl"), h.read(root, "studio.game")
		cloud.edit(online("Obby", change))
		local ok, message = pcall(h.refused, { "pull", root }, 2, { word }, cloud.env)
		assert(ok, name .. ": " .. tostring(message))
		h.sameFiles(before, h.files(root, "src"), name)
		h.sameFiles(edit, h.files(root, "changes"), name)
		assert(h.read(root, "base/Place.rbxl") == base and h.read(root, "studio.game") == info, name .. ": base or studio.game changed")
	end
	conflict("changed on both sides", function(root) h.write(root, MAIN, "-- ici\n") end,
		function(p) p.ServerScriptService.Main.Source = "-- en ligne\n" end, "Main")
	conflict("removed here, changed online", function(root) fs.removeFile(root .. "/" .. MAIN) end,
		function(p) p.ServerScriptService.Main.Source = "-- en ligne\n" end, "Main")
	conflict("changed here, removed online", function(root) h.write(root, MAIN, "-- ici\n") end,
		function(p) p.ServerScriptService.Main:Destroy() end, "Main")
	conflict("the target of an edit is gone", function(root) h.write(root, "changes/a.edit", "set Workspace/Map/Door Transparency 0.5\n") end,
		function(p) p.Workspace.Map.Door:Destroy() end, "a.edit")
	conflict("same property on both sides", function(root) h.write(root, "changes/a.edit", "set Workspace/Map/Door Transparency 0.5\n") end,
		function(p) p.Workspace.Map.Door.Transparency = 0.9 end, "a.edit")
end)
-- The online version removes the first twin: work done here on another twin must
-- stay on that one, or be a conflict. Never land on its neighbour in silence.
scenario("twins: local work never jumps to a neighbour", function()
	local root, cloud = pulled("Scripts")
	h.write(root, "src/ServerScriptService/Twin[2].server.luau", "return 'mine'\n")
	local new = online("Scripts", function(p) p.ServerScriptService.Twin:Destroy() end)
	cloud.edit(new)
	local answer = h.studio({ "pull", root }, cloud.env)
	if answer.ok then
		-- Twins 1, 2, 3 were "return 1", "return 2", "return 3": 2 is now first.
		h.expect(new, h.build(root), { { "set", "ServerScriptService/Twin", "Source", "string", "return 'mine'\n" } })
	else
		assert(answer.code == 2, answer.text)
		assert(h.read(root, "src/ServerScriptService/Twin[2].server.luau") == "return 'mine'\n", "local work was lost")
	end
	root, cloud = pulled("Obby")
	h.write(root, "changes/a.edit", "set Workspace/Map/Step[3] Transparency 0.875\n")
	new = online("Obby", function(p) p.Workspace.Map.Step:Destroy() end)
	cloud.edit(new)
	answer = h.studio({ "pull", root }, cloud.env)
	if answer.ok then
		h.expect(new, h.build(root), { { "set", "Workspace/Map/Step[2]", "Transparency", "float32", "0.875" } })
	else
		assert(answer.code == 2 and string.find(answer.text, "a.edit", 1, true), answer.text)
	end
end)
scenario("the same change on both sides is not a conflict", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- pareil\n")
	cloud.edit(online("Obby", function(p) p.ServerScriptService.Main.Source = "-- pareil\n" end))
	h.good({ "pull", root }, cloud.env)
	assert(h.read(root, MAIN) == "-- pareil\n" and h.version(root) == 2, "wrong result")
end)
scenario("a cut download changes nothing", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- ici\n")
	cloud.edit(online("Obby", function(p) p.ReplicatedStorage.Rules.Source = "return 1" end))
	local before, base = h.files(root, "src"), h.read(root, "base/Place.rbxl")
	cloud.fault({ path = "/cdn", cut = true, times = 9 })
	h.refused({ "pull", root }, 1, {}, cloud.env)
	h.sameFiles(before, h.files(root, "src"), "cut download")
	assert(h.read(root, "base/Place.rbxl") == base and h.version(root) == 1, "base or version changed")
end)

------------------------------------------------------------------ send

scenario("send a draft, then publish", function()
	local root, cloud = pulled("Obby")
	local data = h.game("Obby")
	h.write(root, MAIN, "-- v2\n")
	h.write(root, "changes/a.edit", "add Workspace/Map Part Lamp\nremove Workspace/Map/OldWall\n")
	local built = h.build(root)
	local changes = { { "set", "ServerScriptService/Main", "Source", "string", "-- v2\n" }, { "add", "Workspace/Map", "Part", "Lamp" }, { "remove", "Workspace/Map/OldWall" } }
	h.expect(data, built, changes)
	local draft = h.good({ "push", root }, cloud.env)
	assert(string.find(draft.text, "Main", 1, true) and string.find(draft.text, "Lamp", 1, true), "changes are not listed: " .. draft.text)
	assert(cloud.online() == built, "other bytes were sent")
	local versions = cloud.versions()
	assert(#versions == 2 and not versions[2].published, "the draft was published")
	assert(h.version(root) == 2, "studio.game does not know version 2")
	-- What was sent is the new start: nothing is applied twice.
	assert(h.build(root) == built, "building after a push changes the game")
	h.good({ "pull", root }, cloud.env)
	assert(h.build(root) == built, "pulling after a push changes the game")
	h.write(root, RULES, "return { lives = 5 }\n")
	h.good({ "push", root, "--live", h.PLACE }, cloud.env)
	versions = cloud.versions()
	assert(#versions == 3 and versions[3].published == true, "not published")
	table.insert(changes, { "set", "ReplicatedStorage/Rules", "Source", "string", "return { lives = 5 }\n" })
	h.expect(data, cloud.online(), changes)
	assert(cloud.uploads() == 2, "one upload per push expected")
	assert(h.version(root) == 3, "studio.game does not know version 3")
end)
scenario("Blood code is sent once, not twice", function()
	local new = h.folder("Demo")
	h.good({ "new", new })
	local data = fs.readFile(FIXTURES .. "/baseplate-751.rbxl")
	local root, cloud = pulled("Studio", data)
	for _, part in { "code", "maps", "ui", "models" } do
		for path, text in h.files(new, part) do h.write(root, path, text) end
	end
	local built = h.build(root)
	h.good({ "push", root }, cloud.env)
	assert(cloud.online() == built, "other bytes were sent")
	h.expect(built, h.build(root), {})
	h.good({ "pull", root }, cloud.env)
	h.expect(built, h.build(root), {})
	h.good({ "push", root }, cloud.env)
	h.expect(built, cloud.online(), {})
end)
-- After a push, the Blood additions are part of the online game, where other
-- people work. Their work is kept, or somebody is told: never lost in silence.
local TOWER = "add Tower 0 10 0 4 20 4\npaint 16711680\n"
local function tower(change: (any) -> ()): (string, any, string)
	local root, cloud = pulled("Studio", fs.readFile(FIXTURES .. "/baseplate-751.rbxl"))
	h.write(root, "maps/Tower.scene", TOWER)
	h.good({ "push", root }, cloud.env)
	local place = roblox.deserializePlace(cloud.online())
	change(place)
	local new = roblox.serializePlace(place)
	cloud.edit(new)
	return root, cloud, new
end
scenario("a link made online to a Blood addition is kept", function()
	local root, cloud, new = tower(function(p)
		local link: any = roblox.Instance.new("ObjectValue")
		link.Name, link.Value, link.Parent = "Link", p.Workspace.Tower, p.Workspace
	end)
	h.good({ "pull", root }, cloud.env)
	local built = format.read((h.build(root)))
	local paths, _, find = format.paths(built)
	assert(paths[format.get(find["Workspace/Link"], "Value")] == "Workspace/Tower", "the link became empty")
end)
scenario("work done online inside a Blood addition is kept or refused", function()
	local root, cloud = tower(function(p)
		local mine: any = roblox.Instance.new("Script")
		mine.Name, mine.Source, mine.Parent = "Mine", "-- travail", p.Workspace.Tower
	end)
	local answer = h.studio({ "pull", root }, cloud.env)
	if answer.ok then answer = h.studio({ "build", root }) end
	if answer.ok then
		local _, _, find = format.paths(format.read(h.read(root, "build/Studio.rbxl")))
		assert(find["Workspace/Tower/Mine"], "the online script was lost, answer: " .. answer.text)
	else
		assert(answer.code == 2 and string.find(answer.text, "Tower", 1, true), answer.text)
	end
end)
scenario("an object that took the name of a Blood addition is kept or refused", function()
	local root, cloud, new = tower(function(p)
		p.Workspace.Tower:Destroy()
		local other: any = roblox.Instance.new("Model")
		other.Name, other.Parent = "Tower", p.Workspace
		local part: any = roblox.Instance.new("Part")
		part.Name, part.Parent = "À moi", other
	end)
	local answer = h.studio({ "pull", root }, cloud.env)
	fs.removeFile(root .. "/maps/Tower.scene")
	if answer.ok then answer = h.studio({ "build", root }) end
	if answer.ok then
		h.expect(new, h.read(root, "build/Studio.rbxl"), {})
	else
		assert(answer.code == 2 and string.find(answer.text, "Tower", 1, true), answer.text)
	end
end)
scenario("a Blood addition never replaces an older object in silence", function()
	local data = h.game("Obby")
	local root = h.import("Obby")
	h.write(root, "code/server/Main.blood", "namespace main\n\npub fn main() {\n    print(\"Blood\")\n}\n")
	local answer = h.studio({ "build", root })
	if not answer.ok then
		assert(answer.code == 2 and string.find(answer.text, "ServerScriptService/Main", 1, true), answer.text)
		return
	end
	-- Accepted: then the older script is still there, beside the new one.
	local kept = false
	local old = format.read(data)
	local _, _, find = format.paths(old)
	local code = format.get(find["ServerScriptService/Main"], "Source")
	for _, node in format.read(h.read(root, "build/Obby.rbxl")).nodes do
		if node.class == "Script" and format.get(node, "Source") == code then kept = true end
	end
	assert(kept, "the older script was replaced, answer: " .. answer.text)
end)
scenario("removing a Blood addition removes only it", function()
	local root, cloud = pulled("Studio", fs.readFile(FIXTURES .. "/baseplate-751.rbxl"))
	local first = cloud.online()
	h.write(root, "maps/Tower.scene", TOWER)
	h.write(root, "maps/Wall.scene", "add Wall 9 1 0 1 2 9\n")
	h.good({ "push", root }, cloud.env)
	fs.removeFile(root .. "/maps/Tower.scene")
	h.good({ "push", root }, cloud.env)
	fs.removeFile(root .. "/maps/Wall.scene")
	h.good({ "push", root }, cloud.env)
	h.expect(first, cloud.online(), {})
end)
-- Somebody opens the game in Roblox Studio and saves it (see resave.luau).
local function additions(): (string, any)
	local root, cloud = pulled("Studio", fs.readFile(FIXTURES .. "/baseplate-751.rbxl"))
	local new = h.folder("Demo")
	h.good({ "new", new })
	for _, part in { "code", "maps", "ui", "models" } do
		for path, text in h.files(new, part) do h.write(root, path, text) end
	end
	h.write(root, "maps/Tower.scene", TOWER)
	h.good({ "push", root }, cloud.env)
	return root, cloud
end
-- Additions are made again by each build: Studio's own columns may go with them.
-- Everything else must be equal, and the additions must be there.
local MADE = { "Workspace/Tower", "Workspace/Arena", "Workspace/Forest", "ReplicatedStorage/Rules", "ReplicatedStorage/Models", "ServerScriptService/Main", "StarterGui/Hud" }
local function made(path: string): boolean
	for _, root in MADE do
		if path == root or string.sub(path, 1, #root + 1) == root .. "/" or string.sub(path, 1, #root + 1) == root .. "." or string.sub(path, 1, #root + 1) == root .. ":" then return true end
	end
	return false
end
local function others(before: string, after: string, changes: any)
	local a, b = format.read(before), format.read(after)
	local elsewhere: { [string]: boolean } = {}
	local paths, order = format.paths(a)
	for _, node in order do
		if made(paths[node]) then node.touched = true else elsewhere[node.class] = true end
	end
	compare.apply(a, changes)
	for _, line in compare.diff(a, b, 100000) do
		local class = string.match(line, "^(%w+)%.%w+: property lost")
		if class and not elsewhere[class] then continue end
		assert(made(line) and not string.find(line, ": missing") and not string.find(line, ": unexpected"), line)
	end
end
scenario("saving in Studio changes no value (check of the test itself)", function()
	local before = h.game("City")
	local after = resave(before)
	local appeared, moved = false, false
	for _, line in compare.diff(format.read(before), format.read(after), 100000) do
		local fresh, order = string.find(line, "property appeared"), string.find(line, "order changed")
		appeared, moved = appeared or fresh ~= nil, moved or order ~= nil
		-- Twins trade places when the order turns: their values differ by name only.
		assert(fresh or order or string.find(line, "/Links/Owner") or string.find(line, "/House") or string.find(line, "/Odd/"), line)
	end
	assert(appeared and moved, "nothing was written again")
	-- No twins here, so not one value may differ.
	local base = fs.readFile(FIXTURES .. "/baseplate-751.rbxl")
	local root = h.import("Studio", base)
	h.write(root, "changes/a.edit", "add Workspace Part Bleu\nset Workspace/Bleu Color #5ABB4D\n")
	local built = h.build(root)
	for _, line in compare.diff(format.read(built), format.read(resave(built)), 100000) do
		-- Lune does not know this recent property of the terrain.
		assert(string.find(line, "^Terrain.VoxelGrid") or string.find(line, "property appeared") or string.find(line, "order changed") or string.find(line, "UniqueId: ") or string.find(line, "HistoryId: ") or string.find(line, "ScriptGuid: "), line)
	end
	assert(roblox.deserializePlace(after).Workspace.Town, "Lune cannot open the saved game")
end)
scenario("saved in Studio after a push: no false conflict", function()
	local root, cloud = additions()
	local saved = resave(cloud.online())
	cloud.edit(saved)
	h.write(root, "changes/a.edit", "set Workspace/Baseplate Transparency 0.5\n")
	local change = { { "set", "Workspace/Baseplate", "Transparency", "float32", "0.5" } }
	h.good({ "pull", root }, cloud.env)
	others(saved, h.build(root), change)
	h.good({ "push", root }, cloud.env)
	others(saved, cloud.online(), change)
	-- A second save, then an addition removed here leaves alone.
	saved = resave(cloud.online())
	cloud.edit(saved)
	fs.removeFile(root .. "/maps/Tower.scene")
	h.good({ "pull", root }, cloud.env)
	others(saved, h.build(root), { { "remove", "Workspace/Tower" } })
end)
for _, case in {
	{ "a value that was a default", "Tower", function(p) p.Workspace.Tower:FindFirstChildWhichIsA("BasePart", true).Reflectance = 0.5 end },
	{ "a stored value", "Tower", function(p) p.Workspace.Tower:FindFirstChildWhichIsA("BasePart", true).Color = roblox.Color3.fromRGB(1, 2, 3) end },
	{ "code", "Main", function(p) p.ServerScriptService:FindFirstChildWhichIsA("Script").Source ..= "\n-- en ligne" end },
	{ "a new child", "Tower", function(p) roblox.Instance.new("Folder").Parent = p.Workspace.Tower end },
	{ "a removed child", "Hud", function(p) p.StarterGui.Hud:GetChildren()[1]:Destroy() end },
	{ "an attribute", "Tower", function(p) p.Workspace.Tower:SetAttribute("Niveau", 3) end },
	{ "a tag", "Tower", function(p) p.Workspace.Tower:AddTag("Important") end },
	{ "one of many twins", "Forest", function(p)
		for _, item: any in p.Workspace.Forest:GetDescendants() do
			if item.Name == "Leaves" then item.Transparency = 0.5; return end
		end
	end },
	{ "a text", "Hud", function(p) p.StarterGui.Hud:FindFirstChildWhichIsA("TextLabel", true).Text = "Bravo" end },
} :: { any } do
	scenario("saved in Studio with a real change in an addition: " .. case[1], function()
		local root, cloud = additions()
		local saved = resave(cloud.online(), case[3])
		cloud.edit(saved)
		local answer = h.studio({ "pull", root }, cloud.env)
		if answer.ok then answer = h.studio({ "build", root }) end
		if answer.ok then
			h.expect(saved, h.read(root, "build/Studio.rbxl"), {})
		else
			assert(answer.code == 2 and string.find(answer.text, case[2], 1, true), answer.text)
		end
	end)
end
scenario("two pushes, then the addition is removed", function()
	for _, studio in { false, true } do
		local root, cloud = pulled("Studio", fs.readFile(FIXTURES .. "/baseplate-751.rbxl"))
		local first = cloud.online()
		h.write(root, "maps/Tower.scene", TOWER)
		h.good({ "push", root }, cloud.env)
		h.write(root, "changes/a.edit", "set Workspace/Baseplate Transparency 0.5\n")
		h.good({ "push", root }, cloud.env)
		local sent = cloud.online()
		if studio then
			sent = resave(sent)
			cloud.edit(sent)
			h.good({ "pull", root }, cloud.env)
		end
		fs.removeFile(root .. "/maps/Tower.scene")
		h.good({ "push", root }, cloud.env)
		h.expect(sent, cloud.online(), { { "remove", "Workspace/Tower" } })
		if not studio then h.expect(first, cloud.online(), { { "set", "Workspace/Baseplate", "Transparency", "float32", "0.5" } }) end
	end
end)
scenario("after a conflict: settle it, receive, send", function()
	local root, cloud = pulled("Obby")
	local old = h.read(root, MAIN)
	h.write(root, MAIN, "-- ici\n")
	h.write(root, "changes/a.edit", "remove Workspace/Map/OldWall\n")
	local new = online("Obby", function(p) p.ServerScriptService.Main.Source = "-- en ligne\n" end)
	cloud.edit(new)
	h.refused({ "pull", root }, 2, { "Main" }, cloud.env)
	h.refused({ "push", root }, 2, {}, cloud.env)
	assert(cloud.uploads() == 0, "sent during a conflict")
	h.write(root, MAIN, old)
	h.good({ "pull", root }, cloud.env)
	assert(h.read(root, MAIN) == "-- en ligne\n", "the online version was not received")
	h.write(root, MAIN, "-- en ligne\n-- et ici\n")
	h.good({ "push", root }, cloud.env)
	h.expect(new, cloud.online(), { { "set", "ServerScriptService/Main", "Source", "string", "-- en ligne\n-- et ici\n" }, { "remove", "Workspace/Map/OldWall" } })
end)
scenario("50 000 objects: pull, change, receive, send", function()
	local root, cloud = pulled("Huge")
	h.write(root, "changes/a.edit", "set Workspace/Block200/Brick[17] Transparency 0.5\nremove Workspace/Block3\n")
	local new = online("Huge", function(p) p.Workspace.Block100.Name = "Quartier" end)
	cloud.edit(new)
	h.good({ "pull", root }, cloud.env)
	h.good({ "push", root }, cloud.env)
	h.expect(new, cloud.online(), { { "set", "Workspace/Block200/Brick[17]", "Transparency", "float32", "0.5" }, { "remove", "Workspace/Block3" } })
end)
scenario("a link to a deleted script becomes empty, the others stay", function()
	local data = online("Obby", function(p)
		for _, target in { p.ReplicatedStorage.Rules, p.ServerScriptService.Main } do
			local link: any = roblox.Instance.new("ObjectValue")
			link.Name, link.Value, link.Parent = target.Name, target, p.Workspace
		end
	end)
	local root = h.import("Obby", data)
	fs.removeFile(root .. "/" .. RULES)
	h.expect(data, h.build(root), { { "remove", "ReplicatedStorage/Rules" } })
end)
scenario("publishing needs the right number", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- v2\n")
	h.refused({ "push", root, "--live", "999" }, nil, {}, cloud.env)
	h.refused({ "push", root, "--live" }, nil, {}, cloud.env)
	h.refused({ "push", root, "--lvie", h.PLACE }, nil, {}, cloud.env)
	assert(cloud.uploads() == 0, "something was sent")
end)
scenario("no upload when the online version moved", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- v2\n")
	local new = online("Obby", function(p) p.ReplicatedStorage.Rules.Source = "return 1" end)
	cloud.edit(new)
	h.refused({ "push", root }, 2, {}, cloud.env)
	h.refused({ "push", root, "--live", h.PLACE }, 2, {}, cloud.env)
	assert(cloud.uploads() == 0 and cloud.online() == new, "something was sent")
	assert(h.read(root, MAIN) == "-- v2\n" and h.version(root) == 1, "the project changed")
	-- After receiving, sending works and keeps both changes.
	h.good({ "pull", root }, cloud.env)
	h.good({ "push", root }, cloud.env)
	h.expect(new, cloud.online(), { { "set", "ServerScriptService/Main", "Source", "string", "-- v2\n" } })
end)
scenario("no upload with a mistake, or a class Roblox refuses", function()
	local root, cloud = pulled("Obby")
	h.write(root, "changes/a.edit", "remove Workspace/Nothing\n")
	h.refused({ "push", root }, 2, { "changes/a.edit" }, cloud.env)
	assert(cloud.uploads() == 0, "a broken project was sent")
	for _, class in { "SurfaceAppearance", "UnionOperation", "NegateOperation", "IntersectOperation", "PartOperation", "EditableImage", "EditableMesh", "WrapLayer", "WrapTarget" } do
		h.write(root, "changes/a.edit", `add Workspace/Map {class} Special\n`)
		h.refused({ "push", root }, 2, { "Special" }, cloud.env)
	end
	assert(cloud.uploads() == 0, "a refused class was sent")
	local island, second = pulled("Island")
	h.refused({ "push", island }, 2, { "Arch" }, second.env)
	assert(second.uploads() == 0, "a refused class was sent")
end)
scenario("a lost answer is never followed by a second upload", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- v2\n")
	cloud.fault({ method = "PATCH", path = "/assets", cut = true, times = 9 })
	h.refused({ "push", root }, nil, {}, cloud.env)
	assert(cloud.uploads() == 1, "sent more than once")
	assert(h.read(root, MAIN) == "-- v2\n", "local work was lost")
end)
scenario("versions and rollback", function()
	local root, cloud = pulled("Obby")
	local first = h.game("Obby")
	h.write(root, MAIN, "-- v2\n")
	h.good({ "push", root }, cloud.env)
	assert(string.find(h.good({ "versions", root }, cloud.env).text, "2", 1, true), "version 2 expected")
	h.refused({ "rollback", root, "1", "999" }, nil, {}, cloud.env)
	assert(#cloud.versions() == 2, "rolled back without confirmation")
	h.good({ "rollback", root, "1", h.PLACE }, cloud.env)
	assert(cloud.online() == first and #cloud.versions() == 3, "the first version is not back")
end)
scenario("the key: missing, wrong, never written", function()
	local root, cloud = pulled("Obby")
	h.write(root, MAIN, "-- v2\n")
	h.refused({ "push", root }, nil, { "ROBLOX_API_KEY" }, { STUDIO_ROBLOX_URL = cloud.url, ROBLOX_API_KEY = "" })
	h.refused({ "push", root }, nil, {}, { STUDIO_ROBLOX_URL = cloud.url, ROBLOX_API_KEY = "autre-cle" })
	assert(cloud.uploads() == 0 or #cloud.versions() == 1, "accepted without the key")
	h.good({ "push", root }, cloud.env)
	for path, text in h.files(string.match(root, "^(.*)/") :: string, string.match(root, "([^/]*)$") :: string) do
		assert(not string.find(text, h.KEY, 1, true), "the key is written in " .. path)
	end
end)

h.run(76)
