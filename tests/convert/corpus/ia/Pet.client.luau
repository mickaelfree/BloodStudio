local RunService = game:GetService("RunService")
local pet = Instance.new("Part", workspace)
pet.Name = "Compagnon 🐕"
pet.CFrame = CFrame.new(10, 0, 0)
local target = CFrame.new(0, 0, 0)
local OFFSET = CFrame.new(2, 1, 3)
local t = 0
RunService.RenderStepped:Connect(function(dt)
	t += dt
	local bob = math.sin(t * math.pi) * .5
	pet.CFrame = pet.CFrame:Lerp(target * OFFSET * CFrame.new(0, bob, 0), 1 - 0.001 ^ dt)
end)
