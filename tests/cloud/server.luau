-- SPDX-License-Identifier: GPL-3.0-only
-- A complete fake Roblox Open Cloud for tests. It listens on 127.0.0.1 only.
--   lune run tests/cloud/server.luau PLACE.rbxl [PORT] [PLACE_ID]
-- The first line printed is the address to put in STUDIO_ROBLOX_URL.
-- See tests/cloud/README.md for the files it keeps and the /_test/ controls.
local fs = require("@lune/fs")
local net = require("@lune/net")
local process = require("@lune/process")
local serde = require("@lune/serde")
local stdio = require("@lune/stdio")
local task = require("@lune/task")

local file = process.args[1]
if not file then
	stdio.ewrite("usage: lune run server.luau PLACE.rbxl [PORT] [PLACE_ID]\n")
	process.exit(2)
end
local wanted = tonumber(process.args[2] or "0") or 0
local main = process.args[3] or "123456"
local KEY = process.env.FAKE_ROBLOX_KEY or "fake-key"
local FORBIDDEN = "403403"

local folder = file .. ".versions"
local stateFile = folder .. "/state.json"
if not fs.isDir(folder) then fs.writeDir(folder) end

-- places[id] = { universe, name, versions = { { number, published } } }
local state = { places = {}, nextId = 900001 }
if fs.isFile(stateFile) then state = serde.decode("json", fs.readFile(stateFile)) end
if not state.places[main] then
	state.places[main] = { universe = "777", name = "Place", versions = {} }
end

local function save()
	fs.writeFile(stateFile, serde.encode("json", state, true))
end

local function stored(id, number)
	return fs.readFile(`{folder}/{id}-{number}.rbxl`)
end

local function newest(id)
	local all = state.places[id].versions
	return all[#all]
end

local function addVersion(id, bytes, published)
	local last = newest(id)
	local version = { number = (last and last.number or 0) + 1, published = published }
	fs.writeFile(`{folder}/{id}-{version.number}.rbxl`, bytes)
	table.insert(state.places[id].versions, version)
	if id == main then fs.writeFile(file, bytes) end
	save()
	return version
end

-- A file that changed while the server was stopped is a new online version.
if fs.isFile(file) then
	local bytes = fs.readFile(file)
	local last = newest(main)
	if not last or stored(main, last.number) ~= bytes then addVersion(main, bytes, true) end
end
save()

local log, faults, operations = {}, {}, {}
local config = { polls = 1, operationError = nil }
local origin = ""

local function json(value, status)
	return {
		status = status or 200,
		headers = { ["content-type"] = "application/json" },
		body = serde.encode("json", value),
	}
end

local function refuse(status, code, message)
	return json({ code = code, message = message }, status)
end

local function described(id, version)
	return {
		path = `assets/{id}/versions/{version.number}`,
		createTime = "2026-01-01T00:00:00Z",
		moderationResult = { moderationState = "Approved" },
		-- Like Roblox: an unpublished version has no `published` field.
		published = if version.published then true else nil,
	}
end

local function find(id, number)
	for _, version in state.places[id].versions do
		if version.number == number then return version end
	end
	return nil
end

-- Parts of a multipart/form-data body: name -> { type, filename, data }
local function multipart(request)
	local boundary = (request.headers["content-type"] or ""):match('^multipart/form%-data; boundary="?([%w%-_]+)"?$')
	if not boundary then return nil end
	local parts = {}
	local mark = "--" .. boundary
	if request.body:sub(1, #mark + 2) ~= mark .. "\r\n" then return nil end
	local at = #mark + 3
	while true do
		local headEnd = request.body:find("\r\n\r\n", at, true)
		if not headEnd then return nil end
		local head = request.body:sub(at, headEnd - 1)
		local stop = request.body:find("\r\n" .. mark, headEnd + 4, true)
		local name = head:match('name="([^"]*)"')
		if not stop or not name then return nil end
		parts[name] = {
			type = head:lower():match("content%-type: ([^\r]+)"),
			filename = head:match('filename="([^"]*)"'),
			data = request.body:sub(headEnd + 4, stop - 1),
		}
		local after = stop + 2 + #mark
		local tail = request.body:sub(after, after + 1)
		if tail == "--" then return parts end
		if tail ~= "\r\n" then return nil end
		at = after + 2
	end
end

local function decode(text)
	local ok, value = pcall(serde.decode, "json", text)
	return if ok and type(value) == "table" then value else nil
end

local function upload(id, request)
	local parts = multipart(request)
	local asked = parts and parts.request and decode(parts.request.data)
	local content = parts and parts.fileContent
	if not asked or not content then return refuse(400, "INVALID_ARGUMENT", "Bad form data.") end
	if tostring(asked.assetId) ~= id or asked.assetType ~= "Place" or type(asked.published) ~= "boolean" then
		return refuse(400, "INVALID_ARGUMENT", "Bad asset request.")
	end
	local binary = content.data:sub(1, 8) == "<roblox!"
	local expected = if binary then "application/octet-stream" else "application/xml"
	if content.data:sub(1, 7) ~= "<roblox" or content.type ~= expected or not content.filename then
		return refuse(400, "INVALID_ARGUMENT", "The file is not a place.")
	end
	local name = `op-{#operations + 1}`
	local operation = { path = "operations/" .. name, left = config.polls }
	if config.operationError then
		operation.error = { code = "INTERNAL", message = config.operationError }
	else
		-- The version exists as soon as Roblox has the file, whatever the client hears.
		local version = addVersion(id, content.data, asked.published)
		operation.response = {
			path = "assets/" .. id,
			revisionId = tostring(version.number),
			assetId = id,
			assetType = "Place",
			isPublished = version.published,
		}
	end
	table.insert(operations, operation)
	operations[name] = operation
	return json({ path = operation.path, operationId = name, done = false })
end

local function assets(request, id, rest)
	if id == FORBIDDEN then return refuse(403, "PERMISSION_DENIED", "The key has no access to this place.") end
	if not state.places[id] then return refuse(404, "NOT_FOUND", "Asset not found.") end
	if rest == "" and request.method == "PATCH" then return upload(id, request) end
	if rest == "/versions" and request.method == "GET" then
		local size = tonumber(request.query.maxPageSize or "8") or 0
		if size < 1 or size > 50 then return refuse(400, "INVALID_ARGUMENT", "maxPageSize must be from 1 to 50.") end
		local all, out = state.places[id].versions, {}
		local first = tonumber(request.query.pageToken or "0") or 0
		for i = first + 1, math.min(first + size, #all) do
			table.insert(out, described(id, all[#all + 1 - i]))
		end
		return json({ assetVersions = out, nextPageToken = if first + size < #all then tostring(first + size) else nil })
	end
	if rest == "/versions:rollback" and request.method == "POST" then
		local asked = decode(request.body)
		local number = asked and tostring(asked.assetVersion):match(`^assets/{id}/versions/(%d+)$`)
		if not number then return refuse(400, "INVALID_ARGUMENT", "Bad assetVersion.") end
		if not find(id, tonumber(number)) then return refuse(404, "NOT_FOUND", "Version not found.") end
		return json(described(id, addVersion(id, stored(id, number), false)))
	end
	return refuse(404, "NOT_FOUND", "Unknown route.")
end

local function route(request)
	local path = request.path
	local id, number = path:match("^/cdn/(%d+)/(%d+)$")
	if id then
		if request.headers["x-api-key"] then return { status = 400, body = "The key must never reach the CDN." } end
		if request.query.sig ~= "signed" then return { status = 403, body = "Bad signature." } end
		local bytes = stored(id, number)
		if (request.headers["accept-encoding"] or ""):find("gzip", 1, true) then
			return {
				headers = { ["content-type"] = "application/octet-stream", ["content-encoding"] = "gzip" },
				body = serde.compress("gzip", bytes),
			}
		end
		return { headers = { ["content-type"] = "application/octet-stream" }, body = bytes }
	end
	if request.headers["x-api-key"] ~= KEY then return refuse(401, "UNAUTHENTICATED", "Invalid API Key") end

	local asset, version = path:match("^/asset%-delivery%-api/v1/assetId/(%d+)(.*)$")
	if asset and request.method == "GET" then
		if asset == FORBIDDEN then return refuse(403, "PERMISSION_DENIED", "The key has no access to this place.") end
		local place = state.places[asset]
		local last = place and newest(asset)
		if last and version ~= "" then last = find(asset, tonumber(version:match("^/version/(%d+)$") or "0")) end
		if not last then
			return json({ errors = { { code = 404, message = "Request asset was not found" } } }, 404)
		end
		return json({
			location = `{origin}/cdn/{asset}/{last.number}?sig=signed`,
			requestId = "0",
			isArchived = false,
			assetTypeId = 9,
		})
	end
	local operation = path:match("^/assets/v1/operations/([%w%-_]+)$")
	if operation and request.method == "GET" then
		local found = operations[operation]
		if not found then return refuse(404, "NOT_FOUND", "Operation not found.") end
		found.left -= 1
		if found.left > 0 then return json({ path = found.path, operationId = operation, done = false }) end
		return json({
			path = found.path,
			operationId = operation,
			done = true,
			error = found.error,
			response = found.response,
		})
	end
	local target, rest = path:match("^/assets/v1/assets/(%d+)(.*)$")
	if target then return assets(request, target, rest) end
	if path == "/universes/v1/universes/create" and request.method == "POST" then
		local asked = decode(request.body)
		if not asked or type(asked.templatePlaceId) ~= "number" then
			return refuse(400, "INVALID_ARGUMENT", "templatePlaceId is required.")
		end
		local universe, place = state.nextId, state.nextId + 1
		state.nextId += 2
		state.places[tostring(place)] = { universe = tostring(universe), name = "Untitled Game", versions = {} }
		local template = if fs.isFile(file) then fs.readFile(file) else "<roblox!"
		addVersion(tostring(place), template, false)
		return json({ universeId = universe, rootPlaceId = place })
	end
	local universe, place = path:match("^/cloud/v2/universes/(%d+)/places/(%d+)$")
	if universe and request.method == "PATCH" then
		local found = state.places[place]
		local asked = decode(request.body)
		if not found or found.universe ~= universe then return refuse(404, "NOT_FOUND", "Place not found.") end
		if not asked or type(asked.displayName) ~= "string" or request.query.updateMask ~= "displayName" then
			return refuse(400, "INVALID_ARGUMENT", "Only displayName can change here.")
		end
		found.name = asked.displayName
		save()
		return json({ path = `universes/{universe}/places/{place}`, displayName = found.name })
	end
	return refuse(404, "NOT_FOUND", "Unknown route.")
end

local function control(request)
	local path = request.path
	if path == "/_test/log" then
		local out = json(log)
		if request.method == "DELETE" then log = {} end
		return out
	elseif path == "/_test/state" then
		return json(state)
	elseif path == "/_test/reset" then
		log, faults, config = {}, {}, { polls = 1, operationError = nil }
		return json({ ok = true })
	elseif path == "/_test/config" then
		for name, value in decode(request.body) or {} do config[name] = value end
		return json({ ok = true })
	elseif path == "/_test/fault" then
		local fault = decode(request.body)
		if not fault then return refuse(400, "INVALID_ARGUMENT", "Expected a JSON object.") end
		table.insert(faults, fault)
		return json({ ok = true })
	elseif path == "/_test/edit" then
		-- Someone else saves from Roblox Studio.
		local version = addVersion(request.query.place or main, request.body, request.query.published ~= "false")
		return json({ version = version.number })
	end
	return refuse(404, "NOT_FOUND", "Unknown control.")
end

local function faultFor(request)
	for i, fault in faults do
		if (fault.method or request.method) == request.method
			and request.path:sub(1, #(fault.path or "/")) == (fault.path or "/") then
			if (fault.skip or 0) > 0 then
				fault.skip -= 1
			else
				fault.times = (fault.times or 1) - 1
				if fault.times <= 0 then table.remove(faults, i) end
				return fault
			end
		end
	end
	return nil
end

local function handle(request)
	if request.path:sub(1, 7) == "/_test/" then return control(request) end
	table.insert(log, {
		method = request.method,
		path = request.path,
		host = request.headers.host,
		key = request.headers["x-api-key"] ~= nil,
		size = #request.body,
	})
	-- Used as an HTTPS proxy: refuse, so nothing ever leaves this machine.
	if request.method == "CONNECT" then return { status = 403 } end
	local fault = faultFor(request)
	if not fault then return route(request) end
	if fault.wait then task.wait(fault.wait) end
	local answer = if fault.apply or fault.cut then route(request) else nil
	if fault.cut then
		local headers = answer.headers or {}
		headers["content-length"] = tostring(#answer.body)
		headers.connection = "close"
		return { status = answer.status, headers = headers, body = answer.body:sub(1, #answer.body // 2) }
	end
	return {
		status = fault.status or (answer and answer.status),
		headers = fault.headers or (answer and answer.headers),
		body = fault.body or (answer and answer.body) or "",
	}
end

for attempt = 1, 50 do
	local port = if wanted > 0 then wanted else math.random(20000, 59999)
	local ok, problem = pcall(net.serve, port, { address = "http://127.0.0.1", handleRequest = handle })
	if ok then
		origin = `http://127.0.0.1:{port}`
		print(origin)
		break
	elseif wanted > 0 or attempt == 50 then
		stdio.ewrite(tostring(problem) .. "\n")
		process.exit(1)
	end
end
