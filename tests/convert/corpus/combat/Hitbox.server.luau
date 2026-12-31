local CollectionService = game:GetService("CollectionService")
local Debris = game:GetService("Debris")
local DAMAGE, COOLDOWN = 20, 1.5
local last = {}

local function touched(part, hit)
	local humanoid = hit.Parent and hit.Parent:FindFirstChildOfClass("Humanoid")
	if not humanoid then return end
	local t = os.clock()
	if last[humanoid] and t - last[humanoid] < COOLDOWN then return end
	last[humanoid] = t
	humanoid:TakeDamage(DAMAGE)
	print("aïe", part.Name)
end

for i = 1, 2 do
	local part = Instance.new("Part")
	part.Name = "Lave" .. i
	part.Size = Vector3.new(4, 1, 4)
	part.CFrame = CFrame.new(i * 8, 0.5, 0) * CFrame.Angles(0, math.rad(45 * i), 0)
	part.Anchored = true
	part.Parent = workspace
	CollectionService:AddTag(part, "Lave")
	Debris:AddItem(part, 60)
	part.Touched:Connect(function(hit) touched(part, hit) end)
end
