local Players = game:GetService("Players")
local UserInputService = game:GetService("UserInputService")
local ContextActionService = game:GetService("ContextActionService")
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local format = require(ReplicatedStorage.Shared.Format)
local remotes = ReplicatedStorage:WaitForChild("Remotes")
local player = Players.LocalPlayer
local gui = player:WaitForChild("PlayerGui"):WaitForChild("Main")

local function click()
	remotes.Click:FireServer()
end
gui.ClickMe.Activated:Connect(click)
UserInputService.InputBegan:Connect(function(input, processed)
	if input.KeyCode == Enum.KeyCode.Space and not processed then click() end
end)
ContextActionService:BindAction("Shop", function(_, state)
	if state == Enum.UserInputState.Begin then
		gui.Shop.Visible = not gui.Shop.Visible
	end
	return Enum.ContextActionResult.Sink
end, false, Enum.KeyCode.B)
gui.OpenShop.MouseButton1Click:Connect(function() gui.Shop.Visible = true end)
gui.Shop.Finger.MouseButton1Click:Connect(function()
	local ok, message = remotes.Buy:InvokeServer("Finger")
	gui.Shop.Finger.Text = message
	print(player.Name, ok, message)
end)
player:GetAttributeChangedSignal("Clicks"):Connect(function()
	gui.Count.Text = format(player:GetAttribute("Clicks"))
end)
gui.Count.Text = format(player:GetAttribute("Clicks") or 0)
gui.ClickMe:TweenPosition(UDim2.new(0.5, 0, 0.5, 0), "Out", "Quad", 0.5, true, function()
	print("button at", gui.ClickMe.AbsolutePosition, gui.ClickMe.AbsoluteSize)
end)
