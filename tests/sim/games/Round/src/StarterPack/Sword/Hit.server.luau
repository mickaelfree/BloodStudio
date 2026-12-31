local tool = script.Parent
local Players = game:GetService("Players")
tool.Activated:Connect(function()
	local owner = Players:GetPlayerFromCharacter(tool.Parent)
	for _, other in Players:GetPlayers() do
		local root = other.Character and other.Character:FindFirstChild("HumanoidRootPart")
		if other ~= owner and root and (root.Position - tool.Parent.PrimaryPart.Position).Magnitude < 10 then
			local humanoid = other.Character.Humanoid
			humanoid.Died:Once(function()
				_G.Kills[owner.Name] = (_G.Kills[owner.Name] or 0) + 1
			end)
			humanoid:TakeDamage(60)
		end
	end
end)
