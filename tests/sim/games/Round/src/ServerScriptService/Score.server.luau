repeat task.wait() until shared.Ready
game.ReplicatedStorage.RoundOver.Event:Connect(function()
	local best, most = "nobody", 0
	for name, kills in pairs(_G.Kills) do
		if kills > most then best, most = name, kills end
	end
	print("winner " .. best)
end)
game.Players.PlayerAdded:Connect(function(player)
	print(player.Name .. " joins " .. player.Team.Name)
	assert(player.Team:GetPlayers()[1] == player)
end)
