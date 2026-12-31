local ServerStorage = game:GetService("ServerStorage")
local template = Instance.new("Model", ServerStorage)
template.Name = "Slime"
Instance.new("Humanoid", template)
local alive, MAX = 0, 3
local spots = { Vector3.new(0, 3, 0), Vector3.new(10, 3, 10) }

local function spawnOne(at)
	local slime = template:Clone()
	slime:PivotTo(CFrame.new(at))
	slime.Parent = workspace
	alive += 1
	slime.Humanoid.Died:Once(function()
		alive -= 1
		task.delay(2, slime.Destroy, slime)
	end)
end

task.defer(function()
	local i = 0
	while i < 8 do
		i += 1
		if alive < MAX then spawnOne(spots[(i - 1) % #spots + 1]) end
		task.wait(1.25)
	end
	print("vivants", alive)
end)
