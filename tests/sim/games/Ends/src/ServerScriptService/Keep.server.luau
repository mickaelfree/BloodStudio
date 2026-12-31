local Players = game:GetService("Players")
local store = game:GetService("DataStoreService"):GetDataStore("Keep")
local policies = game:GetService("PolicyService")
Players.PlayerRemoving:Connect(function(player) print("goodbye", player.Name, player:FindFirstChild("PlayerGui") ~= nil) end)
Players.PlayerAdded:Connect(function(player)
	print(player.Name, "restricted", policies:GetPolicyInfoForPlayerAsync(player).ArePaidRandomItemsRestricted)
	local tries, from = 0, os.clock()
	repeat
		tries += 1
		local ok, reason = pcall(store.IncrementAsync, store, player.Name, 1)
		if not ok then print("failed", reason) task.wait(1) end
	until ok
	print(player.Name, "saved after", tries, "tries and", math.round(os.clock() - from), "seconds")
end)
game:BindToClose(function()
	for _, player in Players:GetPlayers() do
		task.wait(2)
		store:SetAsync(player.Name, 0)
		print("closed with", player.Name)
	end
end)
game:BindToClose(function()
	if #Players:GetPlayers() == 2 then task.wait(60) print("too late") end
end)
game:BindToClose(function()
	if Players:FindFirstChild("Zoe") then task.wait(1) error("closed at the end") end
end)
