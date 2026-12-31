--!strict
local store = game:GetService("DataStoreService"):GetDataStore("Stages")

export type Save = { load: (Player) -> number }

local Save = {}

function Save.load(player: Player): number
	local ok, value = pcall(function()
		return store:GetAsync("player_" .. player.UserId)
	end)
	return if ok and value then value else 0
end

function Save.keep(player: Player)
	local ok, reason = pcall(store.SetAsync, store, "player_" .. player.UserId, player.leaderstats.Stage.Value)
	print(ok and `saved {player.Name}` or reason)
end

return Save
