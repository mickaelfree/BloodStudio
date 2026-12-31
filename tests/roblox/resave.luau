-- SPDX-License-Identifier: GPL-3.0-only
-- The same game, as if Roblox Studio had opened and saved it: every default
-- property stored, identifiers filled, children in another order, objects
-- renumbered, everything packed again. No value a person can see changes.
local roblox = require("@lune/roblox")
local format = require("./format")

local db: any = roblox.getReflectionDatabase()
local names: { [string]: { string } } = {}
local function properties(class: string): { string }
	if names[class] then return names[class] end
	local out, at = {}, db:GetClass(class)
	while at do
		for name in at.Properties do table.insert(out, name) end
		at = if at.Superclass then db:GetClass(at.Superclass) else nil
	end
	table.sort(out)
	names[class] = out
	return out
end

-- Other faces of a stored property, or not a saved value at all.
local VIEWS: { [string]: boolean } = {}
for _, name in { "Name", "Parent", "CurrentCamera", "Terrain", "BrickColor", "Color", "Size", "Shape", "Position", "Orientation", "Rotation", "CoordinateFrame", "Font" } do VIEWS[name] = true end

local state = 77
local function word(): number
	state = state * 48271 % 2147483647
	return state
end
local function identifier(): string return string.format("%08x%08x%08x%08x", word(), word(), word(), word()) end

-- `change` edits the game before it is saved, like a person in Studio.
return function(data: string, change: ((any) -> ())?): string
	local place = roblox.deserializePlace(data)
	if change then change(place) end
	-- Values already stored keep their exact bits: only the missing ones are added.
	local stored: { [string]: any } = {}
	for _, group in format.read(roblox.serializePlace(place)).groups do stored[group.class] = group.columns end
	for _, object: any in place:GetDescendants() do
		-- Writing a value back makes Lune store it.
		for _, name in properties(object.ClassName) do
			if VIEWS[name] or string.match(name, "^%l") or stored[object.ClassName][name] then continue end
			pcall(function()
				local value = object[name]
				if value ~= nil then object[name] = value end
			end)
		end
	end
	local written = roblox.serializePlace(place)
	local file = format.read(written)
	local chunks, classes, objects = format.chunks(written)
	local out = {}
	-- Roblox stores tags as shared strings, Lune as plain strings.
	local shared, ranks = {}, {}
	for i, text in file.shared do shared[i] = text end
	local function share(text: string): number
		if not ranks[text] then
			table.insert(shared, text)
			ranks[text] = #shared - 1
		end
		return ranks[text]
	end
	for _, chunk in chunks do
		if chunk.name == "SSTR" then continue end
		if chunk.name == "PRNT" then
			for _, group in file.groups do
				local function add(name: string, kind: number, body: string)
					if #group.nodes > 0 then
						table.insert(out, { name = "PROP", data = string.pack("<I4s4B", group.id, name, kind) .. body, packing = "zstd", reserved = 0 })
					end
				end
				for _, name in { "UniqueId", "HistoryId" } do
					local rows = {}
					for i in group.nodes do
						local old = group.columns[name] and group.columns[name].values[i]
						rows[i] = if old and string.find(old, "[^0]") then old else identifier()
					end
					local planes = {}
					for k = 1, 16 do
						for i = 1, #rows do table.insert(planes, string.char(tonumber(string.sub(rows[i], k * 2 - 1, k * 2), 16) :: number)) end
					end
					add(name, 0x1F, table.concat(planes))
				end
				if group.columns.Source then
					local rows = {}
					for i in group.nodes do rows[i] = string.pack("<s4", "{" .. string.upper(identifier()) .. "}") end
					add("ScriptGuid", 1, table.concat(rows))
				end
			end
			-- Reversed: every parent now lists its children backwards.
			local count = string.unpack("<I4", chunk.data, 2)
			local function turned(at: number): string
				local buf = buffer.fromstring(string.sub(chunk.data, at, at + count * 4 - 1))
				local values, sum = table.create(count, 0), 0
				for i = 0, count - 1 do
					local raw = 0
					for plane = 0, 3 do raw = raw * 256 + buffer.readu8(buf, plane * count + i) end
					sum += if raw % 2 == 0 then raw / 2 else -(raw + 1) / 2
					values[count - i] = sum
				end
				local last = 0
				for i = 0, count - 1 do
					local step = values[i + 1] - last
					last = values[i + 1]
					local raw = if step >= 0 then step * 2 else -step * 2 - 1
					for plane = 3, 0, -1 do
						buffer.writeu8(buf, plane * count + i, raw % 256)
						raw //= 256
					end
				end
				return buffer.tostring(buf)
			end
			chunk.data = string.sub(chunk.data, 1, 5) .. turned(6) .. turned(6 + count * 4)
		elseif chunk.name == "PROP" then
			local _, name = string.unpack("<I4s4", chunk.data)
			if name == "UniqueId" or name == "HistoryId" or name == "ScriptGuid" then continue end
			if name == "Tags" then
				local id, _, kind, at = string.unpack("<I4s4B", chunk.data)
				if kind == 1 then
					local planes = { {}, {}, {}, {} }
					while at <= #chunk.data do
						local text
						text, at = string.unpack("<s4", chunk.data, at)
						local bytes = string.pack(">I4", share(text))
						for k = 1, 4 do table.insert(planes[k], string.sub(bytes, k, k)) end
					end
					local body = ""
					for k = 1, 4 do body ..= table.concat(planes[k]) end
					chunk.data = string.pack("<I4s4B", id, name, 0x1C) .. body
				end
			end
		end
		if chunk.name ~= "END\0" then chunk.packing = "zstd" end
		table.insert(out, chunk)
	end
	if #shared > 0 then
		local parts = { string.pack("<I4I4", 0, #shared) }
		for i, text in shared do table.insert(parts, string.pack("<I4I4I4I4s4", i, 0, 0, 0, text)) end
		local at = if out[1].name == "META" then 2 else 1
		table.insert(out, at, { name = "SSTR", data = table.concat(parts), packing = "zstd", reserved = 0 })
	end
	return format.pack(out, classes, objects)
end
