-- Runs only once the model is placed in Workspace.
local Debris = game:GetService("Debris")
local base = script.Parent.Parent
local spout = script.Parent.PrimaryPart
print("dropper works in " .. base.Name)
while task.wait(1) do
	local ore = Instance.new("Part")
	ore.Name = "Ore"
	ore.Shape = Enum.PartType.Ball
	ore.Size = Vector3.new(1, 1, 1)
	ore.Material = Enum.Material.Neon
	ore.CFrame = spout.CFrame * CFrame.new(0, -2, 0)
	ore.Parent = workspace
	Debris:AddItem(ore, 3)
	base:SetAttribute("Bank", (base:GetAttribute("Bank") or 0) + 5)
end
