-- SPDX-License-Identifier: GPL-3.0-only
-- 500 damaged files, always the same. For each one, `studio` must either refuse
-- it, or keep it exactly and still make a right file after a change.
-- Usage: lune run mutate STUDIO GAMES WORK ROOT FIXTURES
local fs = require("@lune/fs")
local process = require("@lune/process")
local roblox = require("@lune/roblox")
local task = require("@lune/task")
local format = require("./format")
local h = require("./harness")

local COUNT = 500
local FIXTURES = process.args[5]
local WORK = process.args[3]

local state = 20260101
local function roll(low: number, high: number): number
	state = state * 48271 % 2147483647
	return low + state % (high - low + 1)
end

local sources = {}
for _, name in { "Obby", "City", "Interface", "Future", "Latin", "Modern" } do table.insert(sources, { name, h.game(name) }) end
for _, name in { "baseplate-566.rbxl", "baseplate-751.rbxl", "all-instances-415.rbxl", "sharedstring.rbxm", "content-mixed.rbxm", "font.rbxm", "attributes.rbxm", "optionalcoordinateframe-models.rbxm" } do
	table.insert(sources, { name, fs.readFile(FIXTURES .. "/" .. name) })
end

local EXTREMES = { "\0\0\0\0", "\1\0\0\0", "\255\255\255\255", "\255\255\255\127", "\0\0\0\128", "\0\0\0\64" }
local function put(text: string, at: number, new: string): string
	return string.sub(text, 1, at - 1) .. new .. string.sub(text, at + #new)
end

-- Damage inside a chunk that still unpacks well: the deep code must see it.
local function inside(data: string, change: ({ any }) -> string): (string, string)
	local chunks, classes, objects = format.chunks(data)
	local what = change(chunks)
	return format.pack(chunks, classes, objects), what
end
local function pick(chunks: { any }, name: string?): any
	local list = {}
	for _, chunk in chunks do
		if chunk.name ~= "END\0" and #chunk.data > 4 and (not name or chunk.name == name) then table.insert(list, chunk) end
	end
	return list[roll(1, #list)]
end
local function insideByte(name: string?)
	return function(data: string)
		return inside(data, function(chunks)
			local chunk = pick(chunks, name)
			local at = roll(1, #chunk.data)
			chunk.data = put(chunk.data, at, string.char(roll(0, 255)))
			return `one byte of {chunk.name} at {at}`
		end)
	end
end

local damages: { (string) -> (string, string) } = {
	function(data)
		local at = roll(1, #data)
		return put(data, at, string.char(bit32.bxor(string.byte(data, at), bit32.lshift(1, roll(0, 7))))), "one bit at " .. at
	end,
	function(data)
		local size = roll(0, #data - 1)
		return string.sub(data, 1, size), "cut at " .. size
	end,
	function(data)
		local at = roll(17, #data - 4)
		return put(data, at, EXTREMES[roll(1, #EXTREMES)]), "extreme number at " .. at
	end,
	function(data)
		local from, to, size = roll(33, #data - 40), roll(33, #data - 40), roll(1, 40)
		return put(data, to, string.sub(data, from, from + size - 1)), `{size} bytes copied to {to}`
	end,
	function(data)
		local at, size = roll(33, #data - 40), roll(1, 40)
		return string.sub(data, 1, at - 1) .. string.sub(data, at + size), `{size} bytes removed at {at}`
	end,
	function(data)
		return inside(data, function(chunks)
			local a, b = roll(1, #chunks - 1), roll(1, #chunks - 1)
			chunks[a], chunks[b] = chunks[b], chunks[a]
			return `chunks {a} and {b} swapped`
		end)
	end,
	function(data)
		return inside(data, function(chunks)
			local a = roll(1, #chunks - 1)
			if roll(0, 1) == 0 then
				table.remove(chunks, a)
				return `chunk {a} removed`
			end
			table.insert(chunks, a, chunks[a])
			return `chunk {a} twice`
		end)
	end,
	function(data)
		return inside(data, function(chunks)
			local chunk = pick(chunks)
			local at = roll(1, #chunk.data - 3)
			chunk.data = put(chunk.data, at, EXTREMES[roll(1, #EXTREMES)])
			return `extreme number in {chunk.name} at {at}`
		end)
	end,
	function(data)
		return inside(data, function(chunks)
			local chunk = pick(chunks)
			local cut = roll(1, math.min(9, #chunk.data - 1))
			chunk.data = if roll(0, 1) == 0 then string.sub(chunk.data, 1, -1 - cut) else chunk.data .. string.rep("\0", cut)
			return `{chunk.name} is {cut} bytes too short or too long`
		end)
	end,
	insideByte("PRNT"), insideByte("INST"), insideByte("PROP"), insideByte(nil),
	function(data)
		return inside(data, function(chunks)
			local chunk = pick(chunks, "PROP")
			local _, _, at = string.unpack("<I4s4", chunk.data)
			local kind = roll(0, 40)
			chunk.data = put(chunk.data, at, string.char(kind))
			return `type of a property becomes {kind}`
		end)
	end,
}

local function lune(data: string): boolean
	return (pcall(roblox.deserializePlace, data)) or (pcall(roblox.deserializeModel, data))
end

local kept, refused, tolerated = 0, 0, {}
local problems = {}
local function play(number: number, data: string, what: string)
	local root = `{WORK}/mutant{number}`
	fs.writeFile(root .. ".rbxl", data)
	local start = os.clock()
	local answer = h.studio({ "import", root .. ".rbxl", root })
	assert(os.clock() - start < 10, "too slow")
	local valid, file = pcall(format.read, data)
	if not answer.ok then
		-- Refusing a file that is still right is a loss too.
		assert(not (valid and lune(data)), "refused, but the file is right: " .. answer.text)
		assert(not fs.isDir(root), "a folder was left behind")
		refused += 1
		return
	end
	if not valid then
		assert(lune(data), "accepted, but Lune and the strict reader refuse it: " .. string.sub(tostring(file), 1, 200))
		table.insert(tolerated, `{number}: {what}: {string.match(tostring(file), "[^\n]*$") or ""}`)
	end
	local built = h.studio({ "build", root })
	assert(built.ok, "imported, then not built: " .. built.text)
	assert(h.read(root, `build/mutant{number}.rbxl`) == data, "rebuilt bytes differ")
	-- One change in a kept file: right result or clear refusal.
	h.write(root, "changes/a.edit", "add Workspace Folder Ajout\n")
	built = h.studio({ "build", root })
	if built.ok and valid then
		h.expect(data, h.read(root, `build/mutant{number}.rbxl`), { { "add", "Workspace", "Folder", "Ajout" } })
	end
	kept += 1
end

-- Every file is made first, in order: the run order cannot change them.
local mutants = {}
while #mutants < COUNT do
	local source = sources[#mutants % #sources + 1]
	local data, what = damages[(#mutants // #sources) % #damages + 1](source[2])
	table.insert(mutants, { data, source[1] .. ": " .. what })
end
-- SHARE=2/4 tries the second quarter of them, one in four.
local share, shares = h.share()
local mine = {}
for number = 1, COUNT do if number % shares == share % shares then table.insert(mine, number) end end
local next_, done = 1, 0
for _ = 1, 4 do
	task.spawn(function()
		while next_ <= #mine do
			local number = mine[next_]
			next_ += 1
			local data, what = mutants[number][1], mutants[number][2]
			local ok, message = pcall(play, number, data, what)
			if not ok then table.insert(problems, `{number} ({what}): ` .. string.sub(string.gsub(tostring(message), "\n%[Stack Begin%].*", ""), 1, 400)) end
			done += 1
		end
	end)
end
while done < #mine do task.wait(0.02) end
print(`{#mine} damaged files: {refused} refused, {kept} kept exactly, {#problems} problems`)
table.sort(tolerated)
for _, text in tolerated do print("  kept, like Lune does, though not strict: " .. text) end
table.sort(problems)
for i, text in problems do
	if i <= 40 then print("FAIL " .. text) end
end
process.exit(if #problems == 0 then 0 else 1)
