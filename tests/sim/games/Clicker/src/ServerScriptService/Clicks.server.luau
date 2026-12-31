local Players = game:GetService("Players")
local HttpService = game:GetService("HttpService")
local store = game:GetService("DataStoreService"):GetDataStore("Clicks", "v2")
local remotes = game.ReplicatedStorage.Remotes
local prices = require(game.ReplicatedStorage.Shared.Prices)
local data = {}

Players.PlayerAdded:Connect(function(player)
	local saved = store:GetAsync(player.Name)
	local mine = saved and HttpService:JSONDecode(saved) or { clicks = 0, power = 1, items = {} }
	data[player] = mine
	player:SetAttribute("Clicks", mine.clicks)
end)
Players.PlayerRemoving:Connect(function(player)
	store:SetAsync(player.Name, HttpService:JSONEncode(data[player]))
	print(store:GetAsync(player.Name))
	data[player] = nil
end)
remotes.Click.OnServerEvent:Connect(function(player)
	local mine = data[player]
	mine.clicks += mine.power
	player:SetAttribute("Clicks", mine.clicks)
end)
function remotes.Buy.OnServerInvoke(player, name)
	local item = prices[name]
	local mine = data[player]
	if typeof(name) ~= "string" or not item then return false, "unknown item" end
	if mine.clicks < item.price then return false, "too expensive" end
	mine.clicks -= item.price
	mine.power = item.power
	table.insert(mine.items, name)
	player:SetAttribute("Clicks", mine.clicks)
	return true, "enjoy"
end
