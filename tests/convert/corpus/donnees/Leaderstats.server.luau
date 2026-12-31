local Players = game:GetService("Players")
local DataManager = require(script.Parent.DataManager)

--[[
	Crée le tableau des scores d'un joueur.
	Les valeurs viennent de DataManager.
]]
local function onPlayerAdded(player)
	local data = DataManager.load(player)
	if data == nil then
		player:Kick("Données indisponibles, reviens plus tard 🙏")
		return
	end

	local leaderstats = Instance.new("Folder")
	leaderstats.Name = "leaderstats"
	leaderstats.Parent = player

	local coins = Instance.new("IntValue")
	coins.Name, coins.Value = "Pièces", data.Coins
	coins.Parent = leaderstats

	coins:GetPropertyChangedSignal("Value"):Connect(function()
		data.Coins = coins.Value
	end)
	coins.Value += 25
end

Players.PlayerAdded:Connect(onPlayerAdded)
for _, player in ipairs(Players:GetPlayers()) do
	task.spawn(onPlayerAdded, player)
end

Players.PlayerRemoving:Connect(function(player)
	print("sauvé", DataManager.save(player, true))
end)

game:BindToClose(function()
	for _, player in Players:GetPlayers() do DataManager.save(player) end
	task.wait(1);
end)
