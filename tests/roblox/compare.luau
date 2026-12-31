--!native
-- SPDX-License-Identifier: GPL-3.0-only
-- Do two Roblox files hold the same game, except an exact list of changes?
-- The changes are applied to the first game in memory, then both must be equal:
-- a change that did not happen is a difference, exactly like one too many.
-- Usage: lune run compare --diff A.rbxl B.rbxl
local fs = require("@lune/fs")
local process = require("@lune/process")
local roblox = require("@lune/roblox")
local format = require("./format")

local compare = {}

------------------------------------------------------------ expected changes

local function at(file: any, path: string): any
	local _, _, find = format.paths(file)
	return find[path] or error("no object " .. path .. " for an expected change", 0)
end

local function detach(node: any)
	local list = if node.parent then node.parent.children else nil
	if list then table.remove(list, assert(table.find(list, node))) end
end

-- { "set", path, property, type, text }   { "add", parent, class, name }
-- { "remove", path }   { "move", path, parent }   { "rename", path, name }
function compare.apply(file: any, changes: { { string } })
	file.fresh = file.fresh or {}
	file.changed = #changes > 0
	for _, change in changes do
		local verb, path = change[1], change[2]
		if verb == "add" then
			local parent = at(file, path)
			local node = { ref = -2, class = change[3], parent = parent, children = {}, name = change[4], over = {}, touched = true, removed = false, added = true }
			node.over.Name = { change[4], "string" }
			table.insert(parent.children, node)
			table.insert(file.nodes, node)
			continue
		end
		local node = at(file, path)
		if verb == "set" then
			local value: any = change[5]
			if change[4] == "Ref" and value ~= "nil" then value = at(file, value) end
			node.over[change[3]] = { value, change[4] }
			-- A new column gives a value to every object of the class.
			file.fresh[node.class .. "." .. change[3]] = true
		elseif verb == "rename" then
			node.name = change[3]
			node.over.Name = { change[3], "string" }
		elseif verb == "remove" then
			local function drop(gone: any)
				gone.removed = true
				for _, child in gone.children do drop(child) end
			end
			drop(node)
		elseif verb == "move" then
			local parent = at(file, change[3])
			detach(node)
			node.parent, node.touched = parent, true
			table.insert(parent.children, node)
		else
			error("unknown change " .. verb, 0)
		end
	end
end

------------------------------------------------------------- default values

local defaults: { [string]: any } = {}
local API_NAME: { [string]: string } = { size = "Size", shape = "Shape", Color3uint8 = "Color" }
-- Lune's table is older than today's Roblox for these: any value is accepted.
local OLD: { [string]: boolean } = { TopSurface = true, BottomSurface = true, CollisionGroup = true, PhysicalConfigData = true }
-- Lune writes 1.199997 where Roblox has 1.2.
local function near(a: string, b: string): boolean
	if a == b then return true end
	local x, y = string.split(a, " "), string.split(b, " ")
	if #x ~= #y then return false end
	for i, text in x do
		local one, two = tonumber(text), tonumber(y[i])
		if text ~= y[i] and not (one and two and math.abs(one - two) < 1e-4) then return false end
	end
	return true
end
-- The value a property has in a new object, in the text form of format.luau.
-- nil when Lune does not know the property.
function compare.default(class: string, property: string): string?
	local key = class .. "." .. property
	if OLD[property] then return nil end
	if defaults[key] == nil then
		local ok, value = pcall(function()
			local one: any = roblox.Instance.new(class)
			local property = API_NAME[property] or property
			local value = one[property]
			assert(value ~= nil)
			one[property] = value
			local group = format.read(roblox.serializeModel({ one })).groups[1]
			local column = group.columns[property]
			if not column then
				-- Stored under another name: Size is `size`, Color is `Color3uint8`.
				assert(#group.order <= 2)
				for _, name in group.order do
					if name ~= "Name" then column = group.columns[name] end
				end
			end
			return column.values[1]
		end)
		defaults[key] = if ok and type(value) == "string" then value else false
	end
	return defaults[key] or nil
end

------------------------------------------------------------------ comparison

local function show(value: any, paths: any): string
	if value == nil then return "absent" end
	if type(value) == "table" then return "object " .. (paths[value] or "(removed)") end
	local text = string.gsub(tostring(value), "[%c\x80-\xff]", function(c) return string.format("\\x%02X", string.byte(c)) end)
	return if #text > 90 then string.sub(text, 1, 90) .. "... (" .. #value .. " bytes)" else text
end

-- Readable differences, at most `limit`. Empty means the same game.
-- `strict` also compares the objects' order between untouched siblings: always on.
function compare.diff(a: any, b: any, limit: number?): { string }
	local out: { string } = {}
	local max = limit or 30
	local function report(text: string)
		if #out < max then table.insert(out, text) end
	end
	local pathsA, pathsB = format.paths(a), format.paths(b)

	local function sameList(name: string, x: { string }, y: { string })
		if table.concat(x, "\0") ~= table.concat(y, "\0") then report("file: " .. name .. " changed") end
	end
	sameList("META", a.meta, b.meta)
	-- A signature covers the original bytes: it may go when the game changes.
	if a.changed and #b.extra < #a.extra then
		for i, text in a.extra do
			if string.sub(text, 1, 4) == "SIGN" then
				a.extra = table.clone(a.extra)
				table.remove(a.extra, i)
				break
			end
		end
	end
	sameList("unknown chunks", a.extra, b.extra)

	local groupsB: { [string]: any } = {}
	for _, group in b.groups do
		if groupsB[group.class] then report("class " .. group.class .. " is stored twice") end
		groupsB[group.class] = group
	end
	local groupsA: { [string]: any } = {}
	for _, group in a.groups do groupsA[group.class] = group end

	-- Pair the objects: the k-th child of this name and class with the k-th.
	local pair: { [any]: any } = {}
	local function match(listA: { any }, listB: { any }, where: string)
		local waiting: { [string]: { any } } = {}
		local rank: { [any]: number } = {}
		for i, node in listB do
			rank[node] = i
			local key = node.class .. "\0" .. node.name
			local list = waiting[key]
			if list then table.insert(list, node) else waiting[key] = { node } end
		end
		local used: { [string]: number } = {}
		local last = 0
		for _, node in listA do
			if node.removed then continue end
			local key = node.class .. "\0" .. node.name
			local k = (used[key] or 0) + 1
			used[key] = k
			local other = waiting[key] and waiting[key][k]
			if not other then
				report(pathsA[node] .. ": missing (" .. node.class .. ")")
				continue
			end
			pair[node] = other
			if not node.touched then
				if rank[other] < last then report(pathsA[node] .. ": order changed") end
				last = rank[other]
			end
			match(node.children, other.children, pathsA[node])
		end
		for key, list in waiting do
			for k = (used[key] or 0) + 1, #list do
				report(pathsB[list[k]] .. ": unexpected (" .. list[k].class .. ")")
			end
		end
	end
	match(a.roots, b.roots, "")

	local function equal(x: any, y: any): boolean
		if type(x) ~= "table" then return x == y end
		if x.removed then return y == "nil" end
		return pair[x] == y
	end

	-- Values, class by class.
	local fresh = a.fresh or {}
	for _, group in a.groups do
		local other = groupsB[group.class]
		local alive: { any } = {}
		for _, node in group.nodes do
			if pair[node] then table.insert(alive, node) end
		end
		if not other then continue end -- Its objects are gone, or already reported.
		if group.service ~= other.service then report("class " .. group.class .. ": service flag changed") end
		-- True when object i is still object i: then equal raw columns need no decoding.
		local still = #group.nodes == #other.nodes
		for i, node in group.nodes do
			if not still then break end
			still = pair[node] == other.nodes[i]
		end
		for _, name in group.order do
			local x, y = group.columns[name], other.columns[name]
			if not y then
				if #alive > 0 then report(group.class .. "." .. name .. ": property lost") end
				continue
			end
			if x.kind == "opaque" or y.kind == "opaque" then
				if x.code ~= y.code or (still and x.raw ~= y.raw) then
					report(group.class .. "." .. name .. ": unknown column changed")
				elseif not still then
					-- The width is known only when every object has the same.
					local width = if #group.nodes > 0 then #x.raw / #group.nodes else 0
					if width % 1 ~= 0 or #y.raw ~= width * #other.nodes then
						report(group.class .. "." .. name .. ": unknown column has a wrong size")
						continue
					end
					-- Fixed width columns here are not interleaved: see generate.Future.
					for _, node in alive do
						local from, to = (node.index - 1) * width, (pair[node].index - 1) * width
						if string.sub(x.raw, from + 1, from + width) ~= string.sub(y.raw, to + 1, to + width) then
							report(pathsA[node] .. "." .. name .. ": unknown value changed")
						end
					end
				end
				continue
			end
			local quick = still and not x.linked and x.code == y.code and x.raw == y.raw
			for _, node in alive do
				local expected = node.over[name]
				if expected then continue end
				if quick then continue end
				if x.kind ~= y.kind then
					report(pathsA[node] .. "." .. name .. ": type " .. x.kind .. " became " .. y.kind)
					break
				end
				local from, to = x.values[node.index], y.values[pair[node].index]
				if not equal(from, to) then report(pathsA[node] .. "." .. name .. ": " .. show(from, pathsA) .. " -> " .. show(to, pathsB)) end
			end
		end
		for _, name in other.order do
			if group.columns[name] then continue end
			if not fresh[group.class .. "." .. name] then
				report(group.class .. "." .. name .. ": property appeared")
				continue
			end
			-- The others must keep the value they had without the column.
			local usual = compare.default(group.class, name)
			for _, node in alive do
				if node.over[name] then continue end
				local value = other.columns[name].values[pair[node].index]
				if value ~= usual then
					report(pathsA[node] .. "." .. name .. ": was absent, default " .. show(usual, pathsA) .. ", now " .. show(value, pathsB))
				end
			end
		end
	end

	-- Expected values, and sane values for new objects.
	for _, node in a.nodes do
		local other = pair[node]
		if not other then continue end
		for name, wanted in node.over do
			local value, kind = format.get(other, name)
			if value == nil or not equal(wanted[1], value) then
				report(pathsA[node] .. "." .. name .. ": expected " .. show(wanted[1], pathsA) .. ", found " .. show(value, pathsB))
			elseif kind ~= wanted[2] then
				report(pathsA[node] .. "." .. name .. ": expected type " .. wanted[2] .. ", found " .. tostring(kind))
			end
		end
		if node.added then
			for _, name in other.group.order do
				local usual = compare.default(node.class, name)
				local value = format.get(other, name)
				if not node.over[name] and usual and not (type(value) == "string" and near(value, usual)) then
					report(pathsA[node] .. "." .. name .. ": new object, default " .. show(usual, pathsA) .. ", found " .. show(value, pathsB))
				end
			end
		end
	end
	table.sort(out)
	return out
end

-- Differences between two files, once `changes` are made to the first.
function compare.files(a: string, b: string, changes: { { string } }?): { string }
	local before = format.read(a)
	local ok, after = pcall(format.read, b)
	if not ok then return { "the result is not a valid file: " .. tostring(after) } end
	compare.apply(before, changes or {})
	return compare.diff(before, after)
end

if process.args[1] == "--diff" then
	local list = compare.files(fs.readFile(process.args[2]), fs.readFile(process.args[3]))
	for _, line in list do print(line) end
	process.exit(if #list == 0 then 0 else 2)
end
return compare
