-- The keys of the game, said as actions.
local player = game:GetService("Players").LocalPlayer
local context = Instance.new("InputContext")
context.Name = "Play"
context.Parent = player:WaitForChild("PlayerGui")
local action = Instance.new("InputAction")
action.Name = "Break"
action.Parent = context
local key = Instance.new("InputBinding")
key.KeyCode = Enum.KeyCode.B
key.Parent = action
action.Pressed:Connect(function() game.ReplicatedStorage:WaitForChild("Break"):FireServer() end)
game:GetService("RunService"):SetPredictionMode(workspace:WaitForChild("Loose"), Enum.PredictionMode.Off)
