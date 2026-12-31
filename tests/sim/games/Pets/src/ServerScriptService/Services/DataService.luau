local Players = game:GetService("Players")
local RunService = game:GetService("RunService")
local Event = require(game.ReplicatedStorage.Packages.Event)
local DataStoreService = game:GetService("DataStoreService")

local DEFAULT = { coins = 100, pets = {}, settings = { music = true } }
local DataService = { Changed = Event.new(), profiles = {} }

local function copy(value)
	if type(value) ~= "table" then return value end
	local new = {}
	for key, item in pairs(value) do new[key] = copy(item) end
	return new
end
local function reconcile(target, template)
	for key, value in pairs(template) do
		if target[key] == nil then target[key] = copy(value)
		elseif type(value) == "table" then reconcile(target[key], value) end
	end
	return target
end
local function retry(times, fn, ...)
	local result
	for attempt = 1, times do
		result = table.pack(pcall(fn, ...))
		if result[1] then break end
		task.wait(2 ^ attempt)
	end
	return table.unpack(result, 1, result.n)
end

function DataService:Get(player) return self.profiles[player] end
function DataService:Set(player, key, value)
	local profile = assert(self.profiles[player], "no profile")
	profile[key] = value
	self.Changed:Fire(player, key, value)
end
function DataService:Start()
	local store = DataStoreService:GetDataStore("Profiles")
	local function added(player)
		local ok, data = retry(3, store.GetAsync, store, tostring(player.UserId))
		if not ok then player:Kick("data") return end
		self.profiles[player] = reconcile(data or {}, DEFAULT)
		self:Set(player, "coins", self.profiles[player].coins)
	end
	Players.PlayerAdded:Connect(added)
	for _, player in Players:GetPlayers() do task.spawn(added, player) end
	Players.PlayerRemoving:Connect(function(player)
		store:UpdateAsync(tostring(player.UserId), function() return self.profiles[player] end)
		self.profiles[player] = nil
	end)
	game:BindToClose(function() if RunService:IsStudio() then return end end)
end
return DataService
