-- A sword as those of 2008: it slashes, and hurts who touches it meanwhile.
local tool = script.Parent
local blade = tool.Handle
local damage = 0
blade.Touched:connect(function(hit)
	local human = hit.Parent:findFirstChild("Humanoid")
	local owner = game.Players:GetPlayerFromCharacter(tool.Parent)
	if not human or not owner or human == tool.Parent:findFirstChild("Humanoid") or damage == 0 then return end
	local tag = Instance.new("ObjectValue")
	tag.Name = "creator"
	tag.Value = owner
	tag.Parent = human
	game.Debris:AddItem(tag, 2)
	human:TakeDamage(damage)
end)
tool.Activated:connect(function()
	if not tool.Enabled then return end
	tool.Enabled = false
	damage = 10
	wait(1)
	damage = 0
	tool.Enabled = true
end)
