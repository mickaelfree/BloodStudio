local Players = game:GetService("Players")
local base = workspace.Base
local owner = base.Owner
local prefab = game.ServerStorage.Dropper

Players.PlayerAdded:Connect(function(player)
	local stats = Instance.new("Folder", player)
	stats.Name = "leaderstats"
	local cash = Instance.new("NumberValue", stats)
	cash.Name = "Cash"
	cash.Value = 25
end)

base.Door.Touched:Connect(function(hit)
	local player = Players:GetPlayerFromCharacter(hit.Parent)
	if player and owner.Value == nil then
		owner.Value = player
		base.Door.BrickColor = BrickColor.new("Bright green")
		base.Door.CanCollide = false
	end
end)
owner.Changed:Connect(function(player)
	print("base of " .. tostring(player))
end)

for _, button in base.Buttons:GetChildren() do
	button.Touched:Connect(function(hit)
		local player = Players:GetPlayerFromCharacter(hit.Parent)
		if player ~= owner.Value then return end
		local cash = player.leaderstats.Cash
		if cash.Value < button.Cost.Value then return end
		cash.Value -= button.Cost.Value
		local dropper = prefab:Clone()
		dropper:SetPrimaryPartCFrame(base:GetPivot() * CFrame.Angles(0, math.rad(90), 0) + Vector3.new(0, 10, 0))
		dropper.Parent = base
		button:Destroy()
	end)
end

base.Chest.Open.Triggered:Connect(function(player)
	if player ~= owner.Value then return end
	player.leaderstats.Cash.Value += base:GetAttribute("Bank") or 0
	base:SetAttribute("Bank", 0)
end)
base.Bell.Click.MouseClick:Connect(function(player)
	base.Bell.Ring:Play()
	print(player.Name .. " rings the bell")
end)
