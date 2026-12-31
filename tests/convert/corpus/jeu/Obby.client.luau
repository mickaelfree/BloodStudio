local parts = {}
local function platform(name, pos, move)
	local p = Instance.new("Part", workspace)
	p.Name = name p.Anchored = true p.CFrame = CFrame.new(pos)
	parts[#parts + 1] = { part = p, origin = p.CFrame, move = move }
end
platform("Haut", Vector3.new(0, 5, 0), function(t) return CFrame.new(0, math.sin(t) * 3, 0) end)
platform("Tourne", Vector3.new(9, 5, 0), function(t) return CFrame.Angles(0, t % (2 * math.pi), 0) end)
local start = os.clock()
local link
link = game:GetService("RunService").Heartbeat:Connect(function()
	local t = os.clock() - start
	for _, p in parts do p.part.CFrame = p.origin * p.move(t) end
	if t > 20 then link:Disconnect() end
end)
