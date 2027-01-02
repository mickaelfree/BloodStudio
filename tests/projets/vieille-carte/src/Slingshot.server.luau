-- A ball is thrown in front of the player, and goes away after a while.
local tool = script.Parent
tool.Activated:connect(function()
	local body = tool.Parent
	local root = body:findFirstChild("HumanoidRootPart")
	if not root then return end
	local ball = Instance.new("Part")
	ball.Name = "Pellet"
	ball.Shape = Enum.PartType.Ball
	ball.Size = Vector3.new(1, 1, 1)
	ball.TopSurface = Enum.SurfaceType.Smooth
	ball.CFrame = CFrame.new(root.Position + Vector3.new(0, 4, -6))
	ball.Velocity = Vector3.new(0, 20, -40)
	ball.Parent = workspace
	game.Debris:AddItem(ball, 6)
end)
