local wall, ball, house = workspace.Wall, workspace.Ball, workspace.House
assert(wall.Material == Enum.Material.SmoothPlastic and wall.Color == Color3.fromRGB(0x11, 0x22, 0x33) and wall.Shape == Enum.PartType.Block)
assert(wall:IsA("BasePart") and wall:IsA("Part") and not wall:IsA("Model") and wall.ClassName == "Part" and wall:GetFullName() == "Workspace.Wall")

local hit = workspace:Raycast(Vector3.new(0, 5, 0), Vector3.new(0, 0, -100))
assert(hit and hit.Instance == wall and hit.Position == Vector3.new(0, 5, -19) and hit.Normal == Vector3.zAxis and hit.Distance == 19)
hit = workspace:Raycast(Vector3.new(0, 5, 0), Vector3.new(50, 0, 0))
assert(hit.Instance == ball and hit.Position == Vector3.new(28, 5, 0) and hit.Normal == -Vector3.xAxis)
local params = RaycastParams.new()
params.FilterDescendantsInstances = { wall }
assert(workspace:Raycast(Vector3.new(0, 5, 0), Vector3.new(0, 0, -100), params) == nil)
params.FilterType = Enum.RaycastFilterType.Include
assert(workspace:Raycast(Vector3.new(0, 5, 0), Vector3.new(0, 0, -100), params).Instance == wall)
assert(workspace:Raycast(Vector3.new(0, 5, 0), Vector3.new(0, 0, -10)) == nil)
assert(#workspace:GetPartBoundsInRadius(Vector3.new(30, 5, 0), 3) == 1 and #workspace:GetPartBoundsInBox(CFrame.new(0, 5, -20), Vector3.one) == 1)

-- A model turns around its primary part and keeps its shape.
local lamp, roof = house.Lamp, house.Roof
assert(house:GetPivot() == roof.CFrame and near == nil)
local before = roof.CFrame:ToObjectSpace(lamp.CFrame)
house:PivotTo(CFrame.new(0, 50, 0) * CFrame.Angles(0, 1, 0))
assert(roof.CFrame:ToObjectSpace(lamp.CFrame):FuzzyEq(before) and roof.Position == Vector3.new(0, 50, 0))
roof.Orientation = Vector3.new(0, 90, 0)
assert(math.abs(roof.Orientation.Y - 90) < 1e-3 and roof.Position == Vector3.new(0, 50, 0))

local twin = house:Clone()
assert(twin.Parent == nil and twin.PrimaryPart == twin.Roof and twin.Lamp.Weld.Part1 == twin.Roof and twin.Roof ~= roof)
assert(lamp:HasTag("Night") and twin.Lamp:HasTag("Light"))
local CollectionService = game:GetService("CollectionService")
local added = 0
CollectionService:GetInstanceAddedSignal("Light"):Connect(function() added += 1 end)
assert(#CollectionService:GetTagged("Light") == 1)
twin.Parent = workspace
assert(added == 1 and #CollectionService:GetTagged("Light") == 2)
local removed
twin.ChildRemoved:Connect(function(item) removed = item.Name end)
twin.Roof:Destroy()
assert(removed == "Roof" and twin:FindFirstChild("Roof") == nil)
twin:Destroy()
assert(#CollectionService:GetTagged("Light") == 1 and not pcall(function() twin.Parent = workspace end))

local odd = workspace:FindFirstChild("Odd\\name")
assert(odd:GetAttribute("a") == "hello" and odd:GetAttribute("b") == true and odd:GetAttribute("c") == Vector3.new(1, 2, 3) and odd:GetAttribute("d") == Color3.new(1, 0, 0))
local seen = {}
odd.AttributeChanged:Connect(function(name) table.insert(seen, name) end)
odd:GetAttributeChangedSignal("a"):Connect(function() table.insert(seen, "a!") end)
odd:SetAttribute("a", 5)
odd:SetAttribute("a", 5)
assert(table.concat(seen, " ") == "a! a")
assert(not pcall(function() odd:SetAttribute("x", workspace) end))

local value = Instance.new("IntValue")
value.Changed:Connect(function(now) seen = now end)
value.Value = 2.4
assert(seen == 2 and value.Value == 2)
assert(not pcall(Instance.new, "NotAClass") and not pcall(function() value.Value = {} end))
local loop = Instance.new("Folder")
local inner = Instance.new("Folder", loop)
assert(not pcall(function() loop.Parent = inner end))
local count = 0
workspace.DescendantAdded:Connect(function() count += 1 end)
loop.Parent = workspace
assert(count == 2 and inner:IsDescendantOf(workspace) and workspace:IsAncestorOf(inner) and inner:FindFirstAncestorOfClass("Workspace") == workspace)
task.spawn(function()
	assert(loop:WaitForChild("Late").Name == "Late")
	print("late child found")
end)
assert(loop:WaitForChild("Never", 0.2) == nil)
Instance.new("Part", loop).Name = "Late"
lamp.BrickColor = BrickColor.new("Really red")
assert(lamp.Color == Color3.new(1, 0, 0) and lamp.BrickColor.Name == "Really red")

local npc = Instance.new("Model")
local root = Instance.new("Part")
root.Name = "HumanoidRootPart"
root.Parent = npc
local human = Instance.new("Humanoid", npc)
npc.Parent = workspace
human:MoveTo(Vector3.new(32, 0, 0))
local reached = human.MoveToFinished:Wait()
assert(reached and root.Position.X == 32)
local deaths = 0
human.Died:Connect(function() deaths += 1 end)
Instance.new("ForceField", npc)
human:TakeDamage(500)
assert(human.Health == 100)
npc.ForceField:Destroy()
human:TakeDamage(500)
human.Health = 0
assert(deaths == 1 and human.Health == 0)
-- Tables with instances as keys keep the same order at every play.
local places, order = {}, {}
for i = 1, 12 do places[Instance.new("Folder")] = i end
for _, i in pairs(places) do table.insert(order, i) end
for folder, i in places do table.insert(order, i) places[folder] = nil end
assert(next(places) == nil and table.concat(order, " ") == "1 2 3 4 5 6 7 8 9 10 11 12 1 2 3 4 5 6 7 8 9 10 11 12")
assert(not pcall(function() for _ in workspace do end end))
-- Stored sequences and fonts are real values, and can be replaced.
local glow, label = workspace.Glow, workspace.Label
assert(glow.Transparency.Keypoints[2].Value == 0.75 and glow.Color.Keypoints[1].Value == Color3.new(1, 0, 0))
glow.Transparency = NumberSequence.new(0)
assert(label.FontFace.Weight.Value == 700)
label.FontFace = Font.fromName("Arial")
workspace.Flag.Value = 1 :: any
assert(workspace.Flag.Value == true)
print("world fine")
