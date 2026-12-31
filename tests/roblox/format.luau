--!native
-- SPDX-License-Identifier: GPL-3.0-only
-- Strict reader of binary Roblox files, written only from the public format
-- description (rbx-dom, docs/binary.md). It shares nothing with studio/rbxl on purpose.
-- Anything it cannot explain is an error, never a silent skip.
local serde = require("@lune/serde")
local lz4 = require("./lz4")

local format = {}

format.MAGIC = "<roblox!\x89\xff\x0d\x0a\x1a\x0a\0\0"
local LIMIT = 512 * 1024 * 1024
local ZSTD = "\x28\xb5\x2f\xfd"

export type Chunk = { name: string, data: string, packing: string, reserved: number }
export type Node = {
	ref: number, class: string, parent: Node?, children: { Node }, name: string,
	group: any, index: number, over: { [string]: any }, touched: boolean, removed: boolean, added: boolean,
}

----------------------------------------------------------------- containers

function format.chunks(data: string): ({ Chunk }, number, number)
	assert(string.sub(data, 1, 16) == format.MAGIC, "bad header")
	assert(#data >= 32, "short header")
	local classes, objects, zero1, zero2 = string.unpack("<i4i4I4I4", data, 17)
	assert(zero1 == 0 and zero2 == 0, "reserved header bytes are used")
	local list: { Chunk } = {}
	local at = 33
	while true do
		assert(at + 15 <= #data, "file cut inside a chunk header")
		local name = string.sub(data, at, at + 3)
		local packed, size, reserved = string.unpack("<I4I4I4", data, at + 4)
		at += 16
		local length = if packed == 0 then size else packed
		assert(at + length - 1 <= #data, "file cut inside chunk " .. name)
		assert(size <= LIMIT, "chunk too large")
		local body = string.sub(data, at, at + length - 1)
		at += length
		local packing = "raw"
		if packed ~= 0 then
			if string.sub(body, 1, 4) == ZSTD then
				packing = "zstd"
				body = serde.decompress("zstd", body)
			else
				packing = "lz4"
				body = lz4.unpack(body, size)
			end
			assert(#body == size, "wrong unpacked size in " .. name)
		end
		table.insert(list, { name = name, data = body, packing = packing, reserved = reserved })
		if name == "END\0" then
			assert(body == "</roblox>", "bad end")
			assert(at == #data + 1, "bytes after the end")
			return list, classes, objects
		end
	end
end

function format.pack(chunks: { Chunk }, classes: number, objects: number): string
	local out = { format.MAGIC, string.pack("<i4i4I4I4", classes, objects, 0, 0) }
	for _, chunk in chunks do
		local body, packed = chunk.data, 0
		if chunk.packing == "lz4" then
			body = lz4.pack(chunk.data)
			packed = #body
		elseif chunk.packing == "zstd" then
			body = serde.compress("zstd", chunk.data, 3)
			packed = #body
		end
		table.insert(out, chunk.name .. string.pack("<I4I4I4", packed, #chunk.data, chunk.reserved) .. body)
	end
	return table.concat(out)
end

-------------------------------------------------------------------- numbers

-- The shortest text that gives the same float back, so equal text means equal value.
function format.f32(value: number): string
	if value ~= value then return "nan" end
	local text = ""
	for digits = 6, 9 do
		text = string.format("%." .. digits .. "g", value)
		if string.unpack("<f", string.pack("<f", tonumber(text) :: number)) == value then break end
	end
	return text
end

function format.f64(value: number): string
	if value ~= value then return "nan" end
	local text = ""
	for digits = 15, 17 do
		text = string.format("%." .. digits .. "g", value)
		if tonumber(text) == value then break end
	end
	return text
end
local f32, f64 = format.f32, format.f64

local scratch = buffer.create(8)
local function bitsToFloat(bits: number): number
	buffer.writeu32(scratch, 0, bits)
	return buffer.readf32(scratch, 0)
end

local function unzigzag(raw: number): number
	return if raw % 2 == 0 then raw / 2 else -(raw + 1) / 2
end

---------------------------------------------------------------------- cursor

local Cursor = {}
Cursor.__index = Cursor

local function cursor(text: string)
	return setmetatable({ buf = buffer.fromstring(text), at = 0, size = #text }, Cursor)
end

function Cursor.skip(self: any, count: number): number
	local at = self.at
	assert(count >= 0 and at + count <= self.size, "chunk is too short")
	self.at = at + count
	return at
end
function Cursor.u8(self: any): number return buffer.readu8(self.buf, self:skip(1)) end
function Cursor.u16(self: any): number return buffer.readu16(self.buf, self:skip(2)) end
function Cursor.u32(self: any): number return buffer.readu32(self.buf, self:skip(4)) end
function Cursor.text(self: any): string
	local size = self:u32()
	return buffer.readstring(self.buf, self:skip(size), size)
end
-- Every count is backed by at least `width` bytes per element, so memory stays bounded.
function Cursor.count(self: any, width: number): number
	local count = self:u32()
	assert(count * width <= self.size - self.at, "count larger than the chunk")
	return count
end
-- Interleaved big endian u32.
function Cursor.words(self: any, n: number): { number }
	local at, buf = self:skip(n * 4), self.buf
	local out = table.create(n, 0)
	for i = 0, n - 1 do
		local p = at + i
		out[i + 1] = buffer.readu8(buf, p) * 16777216 + buffer.readu8(buf, p + n) * 65536
			+ buffer.readu8(buf, p + 2 * n) * 256 + buffer.readu8(buf, p + 3 * n)
	end
	return out
end
function Cursor.ints(self: any, n: number): { number }
	local out = self:words(n)
	for i = 1, n do out[i] = unzigzag(out[i]) end
	return out
end
function Cursor.refs(self: any, n: number): { number }
	local out = self:ints(n)
	local sum = 0
	for i = 1, n do
		sum += out[i]
		out[i] = sum
	end
	return out
end
function Cursor.floats(self: any, n: number): { number }
	local out = self:words(n)
	for i = 1, n do
		local raw = out[i]
		out[i] = bitsToFloat(bit32.rrotate(raw, 1))
	end
	return out
end
-- Interleaved values wider than a double: exact bytes as hexadecimal.
function Cursor.wide(self: any, n: number, width: number): { string }
	local at, buf = self:skip(n * width), self.buf
	local out = table.create(n, "")
	local bytes = table.create(width, 0)
	local pattern = string.rep("%02x", width)
	for i = 0, n - 1 do
		for k = 0, width - 1 do bytes[k + 1] = buffer.readu8(buf, at + k * n + i) end
		out[i + 1] = string.format(pattern, table.unpack(bytes))
	end
	return out
end

local function each(n: number, make: (number) -> any): { any }
	local out = table.create(n, "" :: any)
	for i = 1, n do out[i] = make(i) end
	return out
end

local function floats(c: any, n: number, planes: number): { string }
	local read = table.create(planes)
	for k = 1, planes do read[k] = c:floats(n) end
	return each(n, function(i)
		local parts = table.create(planes)
		for k = 1, planes do parts[k] = f32(read[k][i]) end
		return table.concat(parts, " ")
	end)
end

----------------------------------------------------------------------- types

local AXES = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 0, -1 } }
local function namedRotation(id: number): string
	assert(id >= 1 and id <= 36, "unknown rotation")
	local x, y = AXES[(id - 1) // 6 + 1], AXES[(id - 1) % 6 + 1]
	assert(x[1] * y[1] + x[2] * y[2] + x[3] * y[3] == 0, "unknown rotation")
	local z = { x[2] * y[3] - x[3] * y[2], x[3] * y[1] - x[1] * y[3], x[1] * y[2] - x[2] * y[1] }
	local out = {}
	for row = 1, 3 do
		for _, axis in { x, y, z } do table.insert(out, f32(axis[row] + 0)) end
	end
	-- 0 and -0 are the same rotation here: a named rotation has no sign for zero.
	return (string.gsub(table.concat(out, " "), "%-0", "0"))
end

local function packedFloats(c: any, count: number): string
	local parts = table.create(count)
	for k = 1, count do parts[k] = f32(buffer.readf32(c.buf, c:skip(4))) end
	return table.concat(parts, " ")
end

local function cframes(c: any, n: number): { string }
	local turns = each(n, function()
		local id = c:u8()
		return if id == 0 then packedFloats(c, 9) else namedRotation(id)
	end)
	local places = floats(c, n, 3)
	return each(n, function(i) return places[i] .. " " .. turns[i] end)
end

local function bools(c: any, n: number): { string }
	return each(n, function()
		local value = c:u8()
		assert(value <= 1, "a bool is neither 0 nor 1")
		return if value == 1 then "true" else "false"
	end)
end

local function sequence(width: number)
	return function(c: any, n: number)
		return each(n, function()
			local count = c:count(width * 4)
			return count .. ": " .. packedFloats(c, count * width)
		end)
	end
end

local function decimal(c: any, n: number): { string }
	local values = c:words(n)
	return each(n, function(i) return string.format("%d", values[i]) end)
end

type Decoder = (any, number, any) -> { any }
local TYPES: { [number]: { name: string, read: Decoder, linked: boolean? } } = {
	[0x01] = { name = "string", read = function(c, n) return each(n, function() return c:text() end) end },
	[0x02] = { name = "bool", read = bools },
	[0x03] = { name = "int32", read = function(c, n)
		local values = c:ints(n)
		return each(n, function(i) return string.format("%d", values[i]) end)
	end },
	[0x04] = { name = "float32", read = function(c, n) return floats(c, n, 1) end },
	[0x05] = { name = "float64", read = function(c, n)
		return each(n, function() return f64(buffer.readf64(c.buf, c:skip(8))) end)
	end },
	[0x06] = { name = "UDim", read = function(c, n)
		local scale, offset = c:floats(n), c:ints(n)
		return each(n, function(i) return f32(scale[i]) .. " " .. string.format("%d", offset[i]) end)
	end },
	[0x07] = { name = "UDim2", read = function(c, n)
		local sx, sy, ox, oy = c:floats(n), c:floats(n), c:ints(n), c:ints(n)
		return each(n, function(i)
			return string.format("%s %d %s %d", f32(sx[i]), ox[i], f32(sy[i]), oy[i])
		end)
	end },
	[0x08] = { name = "Ray", read = function(c, n) return each(n, function() return packedFloats(c, 6) end) end },
	[0x09] = { name = "Faces", read = function(c, n)
		return each(n, function()
			local value = c:u8()
			assert(value < 64, "bad Faces")
			return tostring(value)
		end)
	end },
	[0x0A] = { name = "Axes", read = function(c, n)
		return each(n, function()
			local value = c:u8()
			assert(value < 8, "bad Axes")
			return tostring(value)
		end)
	end },
	[0x0B] = { name = "BrickColor", read = decimal },
	[0x0C] = { name = "Color3", read = function(c, n) return floats(c, n, 3) end },
	[0x0D] = { name = "Vector2", read = function(c, n) return floats(c, n, 2) end },
	[0x0E] = { name = "Vector3", read = function(c, n) return floats(c, n, 3) end },
	[0x10] = { name = "CFrame", read = cframes },
	[0x12] = { name = "Enum", read = decimal },
	[0x13] = { name = "Ref", linked = true, read = function(c, n, file)
		local values = c:refs(n)
		return each(n, function(i) return file.target(values[i]) end)
	end },
	[0x14] = { name = "Vector3int16", read = function(c, n)
		return each(n, function()
			local at = c:skip(6)
			return string.format("%d %d %d", buffer.readi16(c.buf, at), buffer.readi16(c.buf, at + 2), buffer.readi16(c.buf, at + 4))
		end)
	end },
	[0x15] = { name = "NumberSequence", read = sequence(3) },
	[0x16] = { name = "ColorSequence", read = sequence(5) },
	[0x17] = { name = "NumberRange", read = function(c, n) return each(n, function() return packedFloats(c, 2) end) end },
	[0x18] = { name = "Rect", read = function(c, n) return floats(c, n, 4) end },
	[0x19] = { name = "PhysicalProperties", read = function(c, n)
		return each(n, function()
			local flag = c:u8()
			if flag == 0 then return "default" end
			if flag == 1 then return packedFloats(c, 5) end
			-- 2 announces the acoustic number, 3 a full set with it.
			assert(flag == 2 or flag == 3, "bad PhysicalProperties")
			return if flag == 2 then "default" else packedFloats(c, 6)
		end)
	end },
	[0x1A] = { name = "Color3uint8", read = function(c, n)
		local at = c:skip(n * 3)
		return each(n, function(i)
			local p = at + i - 1
			return string.format("#%02X%02X%02X", buffer.readu8(c.buf, p), buffer.readu8(c.buf, p + n), buffer.readu8(c.buf, p + 2 * n))
		end)
	end },
	[0x1B] = { name = "int64", read = function(c, n) return c:wide(n, 8) end },
	[0x1C] = { name = "SharedString", linked = true, read = function(c, n, file)
		local values = c:words(n)
		return each(n, function(i)
			local text = file.shared[values[i] + 1]
			assert(text, "missing shared string")
			return text
		end)
	end },
	[0x1D] = { name = "Bytecode", read = function(c, n) return each(n, function() return c:text() end) end },
	[0x1E] = { name = "OptionalCFrame", read = function(c, n)
		assert(c:u8() == 0x10, "bad OptionalCFrame")
		local values = cframes(c, n)
		assert(c:u8() == 0x02, "bad OptionalCFrame")
		local present = bools(c, n)
		return each(n, function(i) return if present[i] == "true" then values[i] else "none" end)
	end },
	[0x1F] = { name = "UniqueId", read = function(c, n) return c:wide(n, 16) end },
	[0x20] = { name = "Font", read = function(c, n)
		return each(n, function()
			local family, weight, style, face = c:text(), c:u16(), c:u8(), c:text()
			return string.format("%s|%d|%d|%s", family, weight, style, face)
		end)
	end },
	[0x21] = { name = "SecurityCapabilities", read = function(c, n) return c:wide(n, 8) end },
	[0x22] = { name = "Content", linked = true, read = function(c, n, file)
		local sources = c:ints(n)
		local uris = each(c:count(4), function() return c:text() end)
		local objects = c:refs(c:count(4))
		local outside = c:refs(c:count(4))
		local uri, object = 0, 0
		local out = each(n, function(i)
			if sources[i] == 0 then return "none" end
			if sources[i] == 1 then
				uri += 1
				return "uri " .. assert(uris[uri], "missing content address")
			end
			assert(sources[i] == 2, "bad content source")
			object += 1
			return file.target(assert(objects[object], "missing content object"))
		end)
		assert(uri == #uris and object == #objects and #outside == 0, "unused content")
		return out
	end },
}
format.TYPES = TYPES

------------------------------------------------------------------------ file

local function readFile(data: string): any
	local chunks, classCount, objectCount = format.chunks(data)
	local file: any = { meta = {}, shared = {}, extra = {}, groups = {}, nodes = {}, roots = {}, order = {}, chunks = chunks, bytes = #data }
	local byId: { [number]: any } = {}
	local byRef: { [number]: any } = {}
	local parents: any = nil
	local total = 0
	function file.target(ref: number): any
		if ref == -1 then return "nil" end
		return assert(byRef[ref], "reference to a missing object")
	end
	for _, chunk in chunks do
		local c = cursor(chunk.data)
		local name = chunk.name
		assert(chunk.reserved == 0, "reserved chunk bytes are used")
		if name == "META" then
			for _ = 1, c:count(8) do
				local key = c:text()
				table.insert(file.meta, key .. "=" .. c:text())
			end
		elseif name == "SSTR" then
			assert(c:u32() == 0, "unknown SSTR version")
			for _ = 1, c:count(20) do
				c:skip(16)
				table.insert(file.shared, c:text())
			end
		elseif name == "INST" then
			assert(not parents, "INST after PRNT")
			local id, class, service = c:u32(), c:text(), c:u8()
			assert(service <= 1, "bad service flag")
			assert(not byId[id], "class number used twice")
			local count = c:count(4)
			local refs = c:refs(count)
			local group = { id = id, class = class, service = service, nodes = {}, columns = {}, order = {} }
			for i, ref in refs do
				assert(ref >= 0 and not byRef[ref], "object number used twice")
				local node = { ref = ref, class = class, children = {}, name = class, group = group, index = i, over = {}, touched = false, removed = false, added = false }
				byRef[ref] = node
				table.insert(group.nodes, node)
				table.insert(file.nodes, node)
			end
			if service == 1 then
				for _ = 1, count do assert(c:u8() <= 1, "bad service mark") end
			end
			total += count
			byId[id] = group
			table.insert(file.groups, group)
		elseif name == "PROP" then
			local id, prop = c:u32(), c:text()
			local group = assert(byId[id], "property of an unknown class")
			assert(not group.columns[prop], "property stored twice")
			local kind = c:u8()
			local info = TYPES[kind]
			group.columns[prop] = { name = prop, code = kind, kind = if info then info.name else "opaque", linked = info and info.linked, cursor = c, raw = string.sub(chunk.data, c.at + 1), size = #group.nodes }
			table.insert(group.order, prop)
			if not info then c.at = c.size end
			continue
		elseif name == "PRNT" then
			assert(not parents, "two PRNT chunks")
			assert(c:u8() == 0, "unknown PRNT version")
			local count = c:count(8)
			parents = { c:refs(count), c:refs(count) }
		elseif name == "END\0" then
			c.at = c.size
		else
			table.insert(file.extra, name .. chunk.data)
			c.at = c.size
		end
		assert(c.at == c.size, "bytes left in chunk " .. name)
	end
	assert(#file.groups == classCount and total == objectCount, "header counts are wrong")
	assert(parents, "no PRNT chunk")
	local childRefs, parentRefs = parents[1], parents[2]
	assert(#childRefs == total, "PRNT does not list every object")
	local seen: { [any]: boolean } = {}
	for i, ref in childRefs do
		local node = file.target(ref)
		assert(node ~= "nil" and not seen[node], "PRNT lists an object twice")
		seen[node] = true
		local parent = file.target(parentRefs[i])
		if parent == "nil" then
			table.insert(file.roots, node)
		else
			node.parent = parent
			table.insert(parent.children, node)
		end
	end
	-- Decode every column now: a strict reader has no unread corner.
	for _, group in file.groups do
		for _, column in group.columns do
			local info = TYPES[column.code]
			if info then
				local ok, values = pcall(info.read, column.cursor, column.size, file)
				if not ok then error(group.class .. "." .. column.name .. ": " .. tostring(values), 0) end
				assert(column.cursor.at == column.cursor.size, group.class .. "." .. column.name .. ": bytes left")
				column.values = values
			end
			column.cursor = nil
		end
		local names = group.columns.Name
		if names then
			assert(names.kind == "string", "Name is not a string")
			for i, node in group.nodes do node.name = names.values[i] end
		end
	end
	-- Parents first; anything unreachable is inside a loop.
	local reached = 0
	local stack = table.clone(file.roots)
	while #stack > 0 do
		local node = table.remove(stack) :: any
		reached += 1
		for _, child in node.children do table.insert(stack, child) end
	end
	assert(reached == total, "objects are their own ancestors")
	return file
end

function format.read(data: string): any
	return readFile(data)
end

-- Value and type of one property: `over` holds expected changes.
function format.get(node: Node, name: string): (any, string?)
	local changed = node.over[name]
	if changed then return changed[1], changed[2] end
	local column = node.group and node.group.columns[name]
	if not column then return nil, nil end
	if column.kind == "opaque" then return "?", "opaque" end
	return column.values[node.index], column.kind
end

----------------------------------------------------------------------- paths

function format.escape(name: string): string
	-- tree.txt stays UTF-8: a byte that is not becomes %XX as well.
	local out, at = {}, 1
	while at <= #name do
		local _, bad = utf8.len(name, at)
		if not bad then break end
		table.insert(out, string.sub(name, at, bad - 1) .. string.format("\1%02X", string.byte(name, bad)))
		at = bad + 1
	end
	if at > 1 then
		local text = table.concat(out) .. string.sub(name, at)
		text = string.gsub(text, "[%z\2-\31\127/%[%]%%]", function(c) return string.format("%%%02X", string.byte(c)) end)
		return (string.gsub(text, "\1", "%%"))
	end
	return (string.gsub(name, "[%c/%[%]%%]", function(c) return string.format("%%%02X", string.byte(c)) end))
end

-- Path of every object, parents before children, siblings in file order.
function format.paths(file: any): ({ [any]: string }, { any }, { [string]: any })
	local paths, order, find = {}, {}, {}
	local function visit(children: { any }, prefix: string)
		local seen: { [string]: number } = {}
		for _, node in children do
			if node.removed then continue end
			local count = (seen[node.name] or 0) + 1
			seen[node.name] = count
			local path = prefix .. format.escape(node.name) .. (if count > 1 then `[{count}]` else "")
			paths[node] = path
			find[path] = node
			table.insert(order, node)
			visit(node.children, path .. "/")
		end
	end
	visit(file.roots, "")
	return paths, order, find
end

return format
