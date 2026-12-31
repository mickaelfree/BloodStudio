-- SPDX-License-Identifier: GPL-3.0-only
-- A small fake Roblox that writes down everything a script does: calls,
-- properties, prints and errors, in virtual time. The same script always gives
-- the same lines. It proves equality of two runs, not how Roblox behaves.
local luau = require("@lune/luau")
local roblox = require("@lune/roblox")

local world = { required = {} :: { [string]: boolean } }
local MOST = 6000 -- lines per run
local STEPS = 4000 -- thread resumes per run

local function clean(text: string): string
	text = string.gsub(text, "\nstack traceback:.*$", "")
	text = string.gsub(text, "0x%x+", "0x?")
	text = string.gsub(text, "%[string \"[^\"]*\"%]:%d+: ?", "")
	text = string.gsub(text, "[%w_%./]+:%d+: ", "")
	return text
end

function world.run(name: string, source: string, sources: { [string]: string }?): { string }
	local log: { string } = {}
	local function say(line: string)
		if #log < MOST then table.insert(log, clean(line)) end
	end
	local kinds = setmetatable({}, { __mode = "k" }) :: any -- our tables -> type name

	local function show(value: any, depth: number?): string
		local d = depth or 0
		local kind = type(value)
		if kinds[value] then return tostring(value) end
		if kind == "string" then return if d == 0 then value else string.format("%q", value) end
		if kind == "table" then
			local meta = getmetatable(value)
			if type(meta) == "table" and rawget(meta, "__tostring") then
				local ok, text = pcall(tostring, value)
				return if ok then text else "table!"
			end
			if d > 3 then return "{…}" end
			local parts, list = {}, #value
			for i = 1, math.min(list, 60) do table.insert(parts, show(rawget(value, i), d + 1)) end
			local named = {}
			for k, v in next, value do
				if not (type(k) == "number" and k % 1 == 0 and k >= 1 and k <= list) then table.insert(named, `{show(k, d + 1)}={show(v, d + 1)}`) end
			end
			table.sort(named)
			table.move(named, 1, #named, #parts + 1, parts)
			return "{" .. table.concat(parts, ",") .. "}"
		end
		if kind == "function" or kind == "thread" or kind == "buffer" then return kind end
		return tostring(value)
	end
	local function row(...: any): string
		local out = table.pack(...)
		for i = 1, out.n do out[i] = show(out[i], if type(out[i]) == "string" then 0 else 1) end
		return table.concat(out, " ")
	end

	------------------------------------------------------------ time
	local now, serial, steps = 0, 0, 0
	local queue: { any } = {}
	local dead = setmetatable({}, { __mode = "k" }) :: any
	local function later(at: number, thread: thread, ...: any)
		serial += 1
		table.insert(queue, { at = at, serial = serial, thread = thread, args = table.pack(...) })
	end
	local function resume(thread: thread, ...: any)
		if dead[thread] or coroutine.status(thread) ~= "suspended" then return end
		steps += 1
		local ok, why = coroutine.resume(thread, ...)
		if not ok then say("ERREUR " .. show(why)) end
	end
	local function thread_of(f: any): thread return if type(f) == "thread" then f else coroutine.create(f) end
	local task = {}
	function task.spawn(f, ...) local t = thread_of(f); resume(t, ...); return t end
	function task.defer(f, ...) local t = thread_of(f); later(now, t, ...); return t end
	function task.delay(s, f, ...) local t = thread_of(f); later(now + math.max(s or 0, 0), t, ...); return t end
	function task.wait(s) local d = math.max(s or 0, 1 / 30); later(now + d, coroutine.running(), d); return coroutine.yield() end
	function task.cancel(t) dead[t] = true end
	local function advance(stop: number)
		while #queue > 0 and steps < STEPS do
			local best = 1
			for i = 2, #queue do
				local a, b = queue[i], queue[best]
				if a.at < b.at or (a.at == b.at and a.serial < b.serial) then best = i end
			end
			if queue[best].at > stop then break end
			local e = table.remove(queue, best) :: any
			now = math.max(now, e.at)
			resume(e.thread, table.unpack(e.args, 1, e.args.n))
		end
		now = math.max(now, stop)
	end

	------------------------------------------------------------ signals and objects
	local signals: { any } = {}
	local function signal(label: string)
		local self = {}
		kinds[self] = "RBXScriptSignal"
		local listeners: { any } = {}
		local function connect(_, f)
			local link = { Connected = true, f = f } :: any
			table.insert(listeners, link)
			function link.Disconnect() link.Connected = false end
			return link
		end
		self.label, self.used = label, function() return #listeners > 0 end
		self.Connect = connect
		self.Once = function(_, f)
			local link
			link = connect(nil, function(...) link.Connected = false; f(...) end)
			return link
		end
		self.Wait = function() local t = coroutine.running(); local link; link = connect(nil, function(...) link.Connected = false; later(now, t, ...) end); return coroutine.yield() end
		self.Fire = function(_, ...)
			for _, link in table.clone(listeners) do if link.Connected then task.spawn(link.f, ...) end end
		end
		table.insert(signals, self)
		return setmetatable(self, { __tostring = function() return "Signal " .. label end })
	end

	local EVENTS = { "ed$", "Began$", "Event$", "Stepped$", "Heartbeat$", "Click$", "Idle$", "Died$", "Invoke$", "Enter$", "Leave$", "Down$", "Removing$" }
	local objects = {} :: any
	local create
	local env = {} :: any
	local function env_game() return rawget(env, "game") end
	local stores = {} :: any
	local fails = 0
	local methods = {} :: any
	local function children(o) return objects[o].children end
	function methods.GetService(o, n)
		for _, c in children(o) do if objects[c].props.Name == n then return c end end
		return create(n, n, o)
	end
	function methods.FindFirstChild(o, n) for _, c in children(o) do if objects[c].props.Name == n then return c end end return nil end
	function methods.WaitForChild(o, n) return methods.FindFirstChild(o, n) or create("Folder", n, o) end
	function methods.FindFirstChildOfClass(o, n) for _, c in children(o) do if objects[c].class == n then return c end end return nil end
	methods.FindFirstChildWhichIsA = methods.FindFirstChildOfClass
	function methods.GetChildren(o) return table.clone(children(o)) end
	function methods.GetDescendants(o)
		local out = {}
		local function walk(x) for _, c in children(x) do table.insert(out, c); walk(c) end end
		walk(o)
		return out
	end
	function methods.IsA(o, n) return objects[o].class == n or n == "Instance" or (n == "BasePart" and objects[o].class == "Part") end
	function methods.GetAttribute(o, n) return objects[o].attributes[n] end
	function methods.SetAttribute(o, n, v)
		say(`{o}@{n} = {show(v, 1)}`)
		objects[o].attributes[n] = v
		methods.GetAttributeChangedSignal(o, n):Fire()
	end
	function methods.GetAttributeChangedSignal(o, n) local s = objects[o].signals; s["@" .. n] = s["@" .. n] or signal(`{o}@{n}`); return s["@" .. n] end
	function methods.GetPropertyChangedSignal(o, n) local s = objects[o].signals; s["." .. n] = s["." .. n] or signal(`{o}.{n}`); return s["." .. n] end
	function methods.Clone(o)
		local c = create(objects[o].class, objects[o].props.Name, nil)
		for k, v in objects[o].props do if k ~= "Parent" then objects[c].props[k] = v end end
		for _, x in children(o) do (methods.Clone(x) :: any).Parent = c end
		return c
	end
	function methods.Destroy(o) say(`détruit {o}`); (o :: any).Parent = nil end
	methods.Remove = methods.Destroy
	function methods.FireServer(o, ...) say(`{o}:FireServer {row(...)}`) end
	function methods.FireClient(o, ...) say(`{o}:FireClient {row(...)}`) end
	function methods.FireAllClients(o, ...) say(`{o}:FireAllClients {row(...)}`) end
	function methods.InvokeServer(o, ...) say(`{o}:InvokeServer {row(...)}`); return true, 5 end
	function methods.Fire(o, ...) (o :: any).Event:Fire(...) end
	function methods.BindToClose(o, f) (o :: any).Closed:Connect(f) end
	function methods.GetPlayers(o) return table.clone(children(o)) end
	function methods.Create(_, o, info, goal)
		say(`tween {o} {info} {show(goal, 1)}`)
		local t = create("Tween", "Tween", nil)
		objects[t].play = function() task.delay(0.5, function() for k, v in goal do o[k] = v end; t.Completed:Fire("Completed") end) end
		return t
	end
	function methods.Play(o) say(`joue {o}`); if objects[o].play then objects[o].play() end end
	function methods.LoadAnimation(_, a) return create("AnimationTrack", tostring(a), nil) end
	function methods.JSONEncode(_, v) return show(v, 1) end
	function methods.GenerateGUID() serial += 1; return `guid-{serial}` end
	function methods.GetServerTimeNow() return 1000 + now end
	methods.GetPivot = function(o) return (o :: any).CFrame or roblox.CFrame.new() end
	function methods.UserOwnsGamePassAsync(_, _, id) return id % 2 == 0 end
	-- Saves fail once in three, as real ones sometimes do.
	local function shaky(what: string)
		fails += 1
		if fails % 3 == 2 then say(`{what} échoue`); error(`{what}: 502 API Services rejected request`, 0) end
	end
	function methods.GetDataStore(o, n) stores[n] = stores[n] or create("DataStore", n, nil); return stores[n] end
	methods.GetOrderedDataStore = methods.GetDataStore
	function methods.GetAsync(o, k) shaky("GetAsync"); return objects[o].attributes[k] end
	function methods.SetAsync(o, k, v) shaky("SetAsync"); say(`{o}[{show(k)}] = {show(v, 1)}`); objects[o].attributes[k] = v end
	function methods.UpdateAsync(o, k, f) shaky("UpdateAsync"); local v = f(objects[o].attributes[k]); if v ~= nil then say(`{o}[{show(k)}] := {show(v, 1)}`); objects[o].attributes[k] = v end; return v end
	function methods.RemoveAsync(o, k) objects[o].attributes[k] = nil end

	local HAS_METHODS = { "^Get", "^Set", "^Bind", "^Is", "^Fire", "^Play$", "^Stop$", "^Load", "^Move", "^Apply", "^Take", "^Emit", "^Prompt", "^Add", "^Raycast$", "^Kick$", "^Pivot", "^Unbind", "^Change", "Async$" }
	local meta = {}
	function meta.__index(o, key)
		local data = objects[o]
		if type(key) ~= "string" then error(`invalid argument #2 (string expected, got {type(key)})`, 0) end
		if data.props[key] ~= nil then return data.props[key] end
		if key == "ClassName" then return data.class end
		if key == "Parent" then return nil end
		if data.signals[key] then return data.signals[key] end
		if methods[key] then return methods[key] end
		local child = methods.FindFirstChild(o, key)
		if child then return child end
		for _, pattern in EVENTS do
			if not string.find(key, "^Is") and string.find(key, pattern) then data.signals[key] = signal(`{o}.{key}`); return data.signals[key] end
		end
		for _, pattern in HAS_METHODS do
			if string.find(key, pattern) then return function(_, ...) say(`{o}:{key} {row(...)}`); return nil end end
		end
		if key == "LocalPlayer" then return methods.WaitForChild(o, "Ana") end
		if key == "Character" or key == "PlayerGui" or key == "CurrentCamera" or key == "Humanoid" or key == "HumanoidRootPart" or key == "PrimaryPart" then return create(key, key, o) end
		if data.class == "DataModel" then return methods.GetService(o, key) end
		if data.class == "Folder" or data.class == "Script" or data.props.Parent == env_game() then return create("Folder", key, o) end
		error(`{key} is not a valid member of {data.class} "{o}"`, 0)
	end
	function meta.__newindex(o, key, value)
		local data = objects[o]
		if key == "Parent" then
			local old = data.props.Parent
			if old then local list = children(old); table.remove(list, table.find(list, o) :: number) end
			if value then table.insert(children(value), o) end
		end
		if key == "OnServerInvoke" or key == "OnClientInvoke" or key == "ProcessReceipt" then
			signal(`{o}.{key}`):Connect(function(...) say(`répond {row(value(...))}`) end)
		end
		data.props[key] = value
		say(`{o}.{key} = {show(value, 1)}`)
		if data.signals["." .. key] then data.signals["." .. key]:Fire() end
	end
	function meta.__tostring(o) return objects[o].props.Name end
	function create(class, label, parent): any
		local o = {}
		kinds[o] = "Instance"
		objects[o] = { class = class, props = { Name = label, Parent = parent }, attributes = {}, signals = {}, children = {} }
		setmetatable(o, meta)
		if parent then table.insert(children(parent), o) end
		if class == "Player" then objects[o].props.UserId = #label * 11 end
		return o
	end

	------------------------------------------------------------ globals
	for _, key in { "math", "string", "table", "coroutine", "utf8", "bit32", "buffer", "vector", "next", "ipairs", "pairs", "select", "unpack", "setmetatable", "getmetatable", "rawget", "rawset", "rawequal", "rawlen", "tonumber", "pcall", "xpcall", "error", "assert", "type", "newproxy" } do
		env[key] = (getfenv() :: any)[key] or ({ math = math, string = string, table = table, coroutine = coroutine, utf8 = utf8, bit32 = bit32, buffer = buffer, vector = vector } :: any)[key]
	end
	for key, value in roblox :: any do if string.find(key, "^%u") then env[key] = value end end
	local rolls = 7
	env.Random = { new = function(seed)
		local r = { s = seed or 1 }
		function r.NextNumber(self, a, b) self.s = (self.s * 16807 + 11) % 2147483647; local x = self.s / 2147483647; return if a then a + x * (b - a) else x end
		function r.NextInteger(self, a, b) return math.floor(r.NextNumber(self, a, b + 1)) end
		return r
	end }
	env.math = table.clone(math)
	env.math.random = function(a, b) rolls = (rolls * 16807 + 11) % 2147483647; local x = rolls / 2147483647; if not a then return x end; if not b then a, b = 1, a end; return a + math.floor(x * (b - a + 1)) end
	env.math.randomseed = function() end
	env.TweenInfo = { new = function(...) local text = "TweenInfo " .. row(...); return setmetatable({}, { __tostring = function() return text end }) end }
	env.RaycastParams = { new = function() return {} end }
	env.DateTime = { now = function() return { UnixTimestamp = 1700000000 + math.floor(now) } end }
	local function enum(path: string): any
		local e = {}
		kinds[e] = "EnumItem"
		return setmetatable(e, { __index = function(t, k) if k == "Name" then return string.match(path, "[^.]+$") end; local v = enum(path .. "." .. k); rawset(t, k, v); return v end, __tostring = function() return path end })
	end
	env.Enum = enum("Enum")
	env.os = { clock = function() return now end, time = function() return 1700000000 + math.floor(now) end, date = function(f) return "date " .. tostring(f) end }
	env.tick, env.time = function() return 1700000000 + now end, function() return now end
	env.task, env.wait, env.spawn, env.delay = task, task.wait, task.spawn, task.delay
	env.print = function(...) say(row(...)) end
	env.warn = function(...) say("warn " .. row(...)) end
	env.tostring = function(v) return if type(v) == "table" or kinds[v] then show(v) else clean(tostring(v)) end
	env.typeof = function(v) return kinds[v] or typeof(v) end
	env._G, env.shared, env._VERSION = {}, {}, "Luau"
	env.Instance = { new = function(class, parent) say(`crée {class}`); local o = create(class, class, nil); if parent then o.Parent = parent end; return o end }
	env.game = create("DataModel", "game", nil)
	env.workspace = env.game:GetService("Workspace")
	env.script = create("Script", name, create("Folder", "Dossier", nil))
	local modules = {} :: any
	local load
	env.require = function(m)
		local key = tostring(m)
		world.required[key] = true
		if modules[key] == nil then
			local text = assert(sources and sources[key], `no module {key}`)
			modules[key] = { load(key, text) }
		end
		return modules[key][1]
	end
	function load(label: string, text: string): any
		return luau.load(text, { debugName = label, environment = env, injectGlobals = false, codegenEnabled = false } :: any)()
	end
	-- What generated programs use.
	local budget = 3000
	env.show = env.print
	env.tick = function() budget -= 1; if budget < 0 then error("budget", 0) end; return 1700000000 + now end
	env.same = function(...) return ... end
	env.add = function(a, b) return a + b end

	------------------------------------------------------------ the story
	task.spawn(function() say("rend " .. row(load(name, source))) end)
	advance(2)
	local before = {}
	local players = env.game:GetService("Players")
	local ana = create("Player", "Ana", nil)
	objects[ana].props.Parent = players
	if not methods.FindFirstChild(players, "Ana") then table.insert(children(players), ana) else ana = methods.FindFirstChild(players, "Ana") end
	say("-- Ana arrive")
	players.PlayerAdded:Fire(ana)
	advance(4)
	local OFFERS = { { "acheter", "epee", 1 }, { "epee", 3 }, { 2, 5 }, { "vendre", "potion", 2 }, {}, { { id = "arc", count = 2 } }, { "epee", -1 }, { 0 / 0, "x" }, { true } } :: { any }
	for round = 1, 3 do
		for _, s in table.clone(signals) do
			if not s.used() or string.find(s.label, "PlayerAdded") or string.find(s.label, "PlayerRemoving") or string.find(s.label, "%.Closed$") then continue end
			say(`-- {s.label}`)
			if string.find(s.label, "Server") then for _, offer in OFFERS do s:Fire(ana, table.unpack(offer)) end
			elseif string.find(s.label, "OnClient") then for _, offer in OFFERS do s:Fire(table.unpack(offer)) end
			elseif string.find(s.label, "Stepped") or string.find(s.label, "Heartbeat") then for _ = 1, 5 do s:Fire(1 / 60) end
			elseif string.find(s.label, "Touched") then s:Fire(ana.Character); s:Fire(env.workspace)
			elseif string.find(s.label, "Chatted") then for _, line in { "/aide", "/donner Ana 5", "bonjour é", "/", "/or 3x" } do s:Fire(line) end
			elseif string.find(s.label, "CharacterAdded") then s:Fire(ana.Character)
			elseif string.find(s.label, "Input") then for _, key in { "E", "Q", "One", "W" } do s:Fire({ KeyCode = env.Enum.KeyCode[key], UserInputType = env.Enum.UserInputType.Keyboard }, key == "W") end
			elseif string.find(s.label, "ProcessReceipt") then s:Fire({ PlayerId = ana.UserId, ProductId = round, PurchaseId = `p{round}` })
			else s:Fire(ana, round) end
		end
		advance(now + 10)
	end
	say("-- Ana part")
	players.PlayerRemoving:Fire(ana)
	for _, s in table.clone(signals) do if string.find(s.label, "%.Closed$") then s:Fire() end end
	advance(now + 30)
	return log
end

return world
