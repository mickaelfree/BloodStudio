-- Points for who won the fight, and a tower that one may break.
game.Players.PlayerAdded:connect(function(player)
	local stats = Instance.new("IntValue")
	stats.Name = "leaderstats"
	local kills = Instance.new("IntValue", stats)
	kills.Name = "KOs"
	stats.Parent = player
	player.CharacterAdded:connect(function(body)
		local human = body:WaitForChild("Humanoid")
		human.Died:connect(function()
			local tag = human:findFirstChild("creator")
			if tag and tag.Value then tag.Value.leaderstats.KOs.Value = tag.Value.leaderstats.KOs.Value + 1 end
		end)
		print("root", human.RootPart ~= nil)
	end)
end)
local ask = Instance.new("RemoteEvent")
ask.Name = "Break"
ask.Parent = game.ReplicatedStorage
ask.OnServerEvent:connect(function(player) workspace.Tower.Brick06:Destroy() end)
