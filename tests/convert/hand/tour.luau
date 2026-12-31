--!strict
local Players = game:GetService("Players")
local Rules = require(script.Parent.Rules)
-- Une valeur par joueur
local scores: { [Player]: number } = {}

local function give(player: Player, amount: number): boolean
	if player.leaderstats == nil or amount <= 0 then return false end
	scores[player] = (scores[player] or 0) + amount
	return true
end

Players.PlayerAdded:Connect(function(player)
	give(player, Rules.start(player))
end)
