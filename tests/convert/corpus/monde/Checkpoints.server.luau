local Players = game:GetService("Players")
local stages = workspace:WaitForChild("Stages")
for i = 1, 3 do
	local pad = Instance.new("Part")
	pad.Name = tostring(i)
	pad.Position = Vector3.new(i * 30, 1, 0)
	pad.Parent = stages
end

local function stageOf(p) return p:GetAttribute("Stage") or 1 end

Players.PlayerAdded:Connect(function(player)
	player:SetAttribute("Stage", 1)
	player.CharacterAdded:Connect(function(character)
		task.wait()
		local pad = stages:FindFirstChild(tostring(stageOf(player)))
		if pad then character:PivotTo(CFrame.new(pad.Position + Vector3.yAxis * 4)) end
	end)
end)

for _, pad in ipairs(stages:GetChildren()) do
	pad.Touched:Connect(function(hit)
		local player = hit and Players:GetPlayers()[1]
		if player and tonumber(pad.Name) == stageOf(player) + 1 then
			player:SetAttribute("Stage", tonumber(pad.Name))
			print("étape", pad.Name)
		end
	end)
end
