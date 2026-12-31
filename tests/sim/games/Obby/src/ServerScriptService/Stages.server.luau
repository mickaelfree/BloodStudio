local Players = game:GetService("Players")
local CollectionService = game:GetService("CollectionService")
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local save = require(script.Save)
local stageUp = ReplicatedStorage:WaitForChild("StageUp")

local function checkpoint(stage)
	for _, part in ipairs(CollectionService:GetTagged("Checkpoint")) do
		if part:GetAttribute("Stage") == stage then
			return part
		end
	end
	return nil
end

Players.PlayerAdded:Connect(function(player)
	local leaderstats = Instance.new("Folder")
	leaderstats.Name = "leaderstats"
	local stage = Instance.new("IntValue")
	stage.Name = "Stage"
	stage.Value = save.load(player)
	stage.Parent = leaderstats
	leaderstats.Parent = player
	stageUp:FireClient(player, stage.Value)

	player.CharacterAdded:Connect(function(character)
		local part = checkpoint(stage.Value)
		if part then
			task.wait()
			character:PivotTo(part.CFrame + Vector3.yAxis * 4)
			print(player.Name .. " is back at stage " .. stage.Value)
		end
	end)
end)
Players.PlayerRemoving:Connect(save.keep)

for _, part in CollectionService:GetTagged("Checkpoint") do
	part.Touched:Connect(function(hit)
		local player = Players:GetPlayerFromCharacter(hit.Parent)
		if not player then return end
		local stage = player.leaderstats.Stage
		if part:GetAttribute("Stage") == stage.Value + 1 then
			stage.Value += 1
			part.Color = Color3.fromRGB(0, 255, 0)
			stageUp:FireClient(player, stage.Value)
		end
	end)
end
