--!strict
-- Sauvegarde des joueurs, avec reprises quand le service échoue.
local DataStoreService = game:GetService("DataStoreService")
local store = DataStoreService:GetDataStore("Joueurs_v3")

export type Data = {
	Coins: number,
	Gems: number,
	Inventory: { [string]: number },
	LastSeen: number?,
}

local DEFAULT: Data = { Coins = 100, Gems = 0, Inventory = {}, LastSeen = nil }
local MAX_TRIES = 4

local DataManager = {}
DataManager._cache = {} :: { [number]: Data }

local function deepCopy<T>(value: T): T
	if type(value) ~= "table" then
		return value
	end
	local copy = {}
	for k, v in pairs(value :: any) do
		copy[k] = deepCopy(v)
	end
	return copy :: any
end

local function retry(times: number, action: () -> any): (boolean, any)
	local ok, result
	for attempt = 1, times do
		ok, result = pcall(action)
		if ok then break end
		warn(`essai {attempt}/{times} raté : {result}`)
		task.wait(2 ^ attempt * 0.1)
	end
	return ok, result
end

function DataManager.load(player: Player): Data?
	local key = "u_" .. player.UserId
	local ok, saved = retry(MAX_TRIES, function()
		return store:GetAsync(key)
	end)
	if not ok then return nil end
	local data = saved or deepCopy(DEFAULT)
	-- Les champs ajoutés plus tard
	for name, default in DEFAULT :: any do
		if (data :: any)[name] == nil then (data :: any)[name] = deepCopy(default) end
	end
	DataManager._cache[player.UserId] = data
	return data
end

function DataManager.save(player: Player, leaving: boolean?): boolean
	local data = DataManager._cache[player.UserId]
	if not data then return false end
	data.LastSeen = os.time()
	local ok = retry(MAX_TRIES, function()
		store:UpdateAsync("u_" .. player.UserId, function(old)
			if old and old.LastSeen and old.LastSeen > data.LastSeen then
				return nil -- plus récent ailleurs
			end
			return data
		end)
	end)
	if leaving then DataManager._cache[player.UserId] = nil end
	return ok
end

function DataManager.get(player: Player) return DataManager._cache[player.UserId] end

return DataManager
