local Players = game:GetService("Players")
local TweenService = game:GetService("TweenService")
local player = Players.LocalPlayer
local gui = player.PlayerGui:WaitForChild("Shop")
local Items = require(game:GetService("ReplicatedStorage"):WaitForChild("Items"))

local INFO = TweenInfo.new(0.25, Enum.EasingStyle.Quad, Enum.EasingDirection.Out)
local open = false

local function row(id, item, order)
	local frame = Instance.new("TextButton")
	frame.Name = id
	frame.LayoutOrder = order
	frame.Size = UDim2.new(1, -10, 0, 48)
	frame.BackgroundColor3 = if item.unique then Color3.fromRGB(255, 200, 40) else Color3.fromRGB(40, 40, 60)
	frame.Text = `{item.nom} — {item.prix} 🪙`
	frame.Parent = gui
	frame.Activated:Connect(function()
		game.ReplicatedStorage.Remotes.Buy:FireServer("acheter", id, 1)
	end)
	return frame
end

local ids = {}
for id in Items do table.insert(ids, id) end
table.sort(ids, function(a, b)
	if Items[a].prix ~= Items[b].prix then return Items[a].prix < Items[b].prix end
	return a < b
end)
for order, id in ids do row(id, Items[id], order) end

local toggle = gui:WaitForChild("Toggle")
toggle.MouseButton1Click:Connect(function()
	open = not open
	TweenService:Create(gui, INFO, {
		Position = open and UDim2.fromScale(0.5, 0.5) or UDim2.fromScale(0.5, 1.5),
		Transparency = open and 0 or 1,
	}):Play()
end)
