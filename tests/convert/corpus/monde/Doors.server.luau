local TweenService = game:GetService("TweenService")
local info = TweenInfo.new(1, Enum.EasingStyle.Sine)

for _, name in { "Nord", "Sud" } do
	local door = Instance.new("Part")
	door.Name = "Porte" .. name
	door.CFrame = CFrame.new(0, 5, name == "Nord" and 20 or -20)
	door.Parent = workspace
	local closed = door.CFrame
	local isOpen, busy = false, false
	local prompt = Instance.new("ProximityPrompt", door)
	prompt.Triggered:Connect(function(player)
		if busy then return end
		busy = true
		isOpen = not isOpen
		local tween = TweenService:Create(door, info, { CFrame = if isOpen then closed * CFrame.new(0, 8, 0) else closed })
		tween.Completed:Once(function() busy = false end)
		tween:Play()
		print(player.Name .. (isOpen and " ouvre " or " ferme ") .. door.Name)
	end)
end
