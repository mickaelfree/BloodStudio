-- SPDX-License-Identifier: GPL-3.0-only
-- A fake Roblox for `studio stats`, on 127.0.0.1 only. The first line printed is
-- its address. Place 123456 belongs to universe 777; 403403 refuses the key.
--   POST /_test/fault {"at":"text in the path or body","times":1,"status":429,"headers":{},"body":"","wait":1,"cut":true}
--   POST /_test/config {"polls":2,"empty":"DailyRevenue","path":"…"}   POST /_test/reset   GET /_test/log
local net = require("@lune/net")
local process = require("@lune/process")
local serde = require("@lune/serde")
local stdio = require("@lune/stdio")
local task = require("@lune/task")

local KEY = process.env.FAKE_ROBLOX_KEY or "fake-key"
-- Usual value of a day, in the period before and in the period asked.
local METRICS = {
	DailyActiveUsers = { 1000, 1500 },
	DailyRevenue = { 200, 300 },
	AverageRevenuePerUser = { 0.2, 0.2 },
	PayingUsersCVR = { 0.02, 0.03 },
	AverageSessionLengthMinutes = { 8, 9.5 },
	ForwardD1Retention = { 0.2, 0.1 },
	ForwardD7Retention = { 0.05, 0.05 },
	ForwardD30Retention = { 0.01, 0.01 },
	ClientFpsP10 = { 40, 41 },
	ClientMemoryUsageP90 = { 800, 1200 },
	ClientCrashRate15m = { 0.01, 0.01 },
}
local PERFORMANCE = { ClientFpsP10 = true, ClientMemoryUsageP90 = true, ClientCrashRate15m = true }
local DAY = 86400

local log, faults, operations, config = {}, {}, {}, {}

local function json(value, status)
	-- Lune writes an empty list as an empty object.
	local body = serde.encode("json", value):gsub('"values":{}', '"values":[]'):gsub('"breakdowns":{}', '"breakdowns":[]')
	return { status = status or 200, headers = { ["content-type"] = "application/json" }, body = body }
end
local function decode(text)
	local ok, value = pcall(serde.decode, "json", text)
	return if ok and type(value) == "table" then value else nil
end
local function seconds(text)
	local y, m, d = tostring(text):match("^(%d%d%d%d)%-(%d%d)%-(%d%d)T00:00:00Z$")
	return y and os.time({ year = tonumber(y), month = tonumber(m), day = tonumber(d), hour = 0 })
end
local function wrong(message)
	return json({ error = { code = 2001, message = message } }, 400)
end

local function query(universe, request)
	local asked = decode(request.body)
	local usual = asked and METRICS[asked.metric]
	if not usual then return wrong("Unknown metric.") end
	local from, to = seconds(asked.startTime), seconds(asked.endTime)
	if asked.granularity ~= "OneDay" or not from or not to or from >= to then return wrong("Bad range.") end
	if to > os.time() then return wrong("The end is in the future.") end
	if PERFORMANCE[asked.metric] and from < os.time() - 28 * DAY then return wrong("Beyond the retention period.") end
	local points = {}
	local count = (to - from) // DAY
	for i = 0, count - 1 do
		table.insert(points, { time = os.date("!%Y-%m-%dT00:00:00Z", from + i * DAY), value = usual[if i < count // 2 then 1 else 2] })
	end
	local response = { values = { { breakdowns = {}, dataPoints = points } } }
	if config.empty == asked.metric then response = { values = {} } end
	local path = `universes/{universe}/operations/metrics/op=1.{#operations + 1}`
	local operation = { path = path, left = config.polls or 0, response = response }
	table.insert(operations, operation)
	operations[path] = operation
	if operation.left == 0 then return json({ path = path, done = true, metadata = { createdTime = "2027-01-01T00:00:00Z" }, response = response }) end
	return json({ path = config.path or ("v1/" .. path), done = false }, 202)
end

local function route(request)
	local path, key = request.path, request.headers["x-api-key"]
	local analytics = path:match("^/analytics%-query%-api/v1/(.+)$")
	if analytics then
		if key ~= KEY then return { status = 401, body = "Invalid API Key" } end
		if analytics:find("^universes/403/") then return json({ message = "No access with " .. key }, 403) end
		local universe = analytics:match("^universes/(%d+)/metrics$")
		if universe and request.method == "POST" and request.headers["content-type"] == "application/json" then return query(universe, request) end
		local operation = request.method == "GET" and operations[analytics]
		if not operation then return json({ message = "Unknown operation." }, 404) end
		operation.left -= 1
		if operation.left > 0 then return json({ path = operation.path, done = false }, 202) end
		return json({ path = operation.path, done = true, response = operation.response })
	end
	-- Public pages must never see the key.
	if key then return json({ message = "The key must not come here." }, 400) end
	local place = path:match("^/universes/v1/places/(%d+)/universe$")
	if place then return json({ universeId = if place == "123456" then 777 elseif place == "403403" then 403 else nil, other = 1 }) end
	local id = tonumber(request.query.universeIds)
	if path == "/v1/games" then
		return json({ data = { { id = id, name = "<b>Jeu</b>", playing = 12, visits = 1234567, favoritedCount = 89, maxPlayers = 20 } } })
	elseif path == "/v1/games/votes" then
		return json({ data = { { id = id, upVotes = 90, downVotes = 10 } } })
	end
	return json({ message = "Unknown route." }, 404)
end

local function handle(request)
	local path = request.path
	if path == "/_test/log" then return json(log) end
	if path == "/_test/reset" then log, faults, config = {}, {}, {}; return json({}) end
	if path == "/_test/fault" then table.insert(faults, decode(request.body)); return json({}) end
	if path == "/_test/config" then config = decode(request.body); return json({}) end
	table.insert(log, `{request.method} {path} key={request.headers["x-api-key"] ~= nil} {request.body}`)
	for i, fault in faults do
		if not (path .. request.body):find(fault.at, 1, true) then continue end
		fault.times = (fault.times or 1) - 1
		if fault.times <= 0 then table.remove(faults, i) end
		if fault.wait then task.wait(fault.wait) end
		local answer = route(request)
		if fault.cut then
			answer.headers["content-length"] = tostring(#answer.body)
			answer.headers.connection = "close"
			answer.body = answer.body:sub(1, #answer.body // 2)
			return answer
		end
		return { status = fault.status or answer.status, headers = fault.headers or {}, body = fault.body or answer.body }
	end
	return route(request)
end

for attempt = 1, 50 do
	local port = math.random(20000, 59999)
	local ok, problem = pcall(net.serve, port, { address = "http://127.0.0.1", handleRequest = handle })
	if ok then print(`http://127.0.0.1:{port}`); break end
	if attempt == 50 then stdio.ewrite(tostring(problem) .. "\n"); process.exit(1) end
end
