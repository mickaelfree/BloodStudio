local caught = Instance.new("RemoteEvent")
caught.Name = "Caught"
caught.Parent = game:GetService("ReplicatedStorage")
game:GetService("Players").PlayerAdded:Connect(function(player)
	local stats = Instance.new("Folder")
	stats.Name = "leaderstats"
	local points = Instance.new("IntValue")
	points.Name = "Points"
	points.Parent = stats
	stats.Parent = player
end)
caught.OnServerEvent:Connect(function(player)
	player.leaderstats.Points.Value += 1
end)
