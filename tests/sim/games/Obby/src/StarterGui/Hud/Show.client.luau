local label = script.Parent:WaitForChild("Stage")
game.ReplicatedStorage.StageUp.OnClientEvent:Connect(function(stage)
	label.Text = ("Stage %d"):format(stage)
end)
