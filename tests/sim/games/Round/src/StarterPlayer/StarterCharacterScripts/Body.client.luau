local humanoid = script.Parent:WaitForChild("Humanoid")
print("body of " .. game.Players.LocalPlayer.Name .. " speed " .. humanoid.WalkSpeed)
humanoid.Died:Connect(function() print("client sees a death") end)
