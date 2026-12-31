print("start", game.Players.LocalPlayer.Character.PrimaryPart.Position)
local label = script.Parent.Time
game:GetService("RunService").RenderStepped:Connect(function()
	label.Text = tostring(workspace:GetAttribute("Seconds") or 0)
end)
