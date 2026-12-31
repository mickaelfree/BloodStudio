local status = game.ReplicatedStorage:WaitForChild("Status")
local line = script.Parent.Line
line.Text = status.Value
status:GetPropertyChangedSignal("Value"):Connect(function()
	line.Text = status.Value
end)
