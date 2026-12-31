local RunService = game:GetService("RunService")
local GRAVITY = Vector3.new(0, -196.2, 0)
local shots = {}

local function fire(origin, velocity)
	shots[#shots + 1] = { pos = origin, vel = velocity, age = 0 }
end

RunService.Heartbeat:Connect(function(dt)
	for i = #shots, 1, -1 do
		local s = shots[i]
		s.vel += GRAVITY * dt
		s.pos += s.vel * dt
		s.age += dt
		if s.pos.Y < 0 or s.age > 5 then
			print(("impact en (%.2f, %.2f)"):format(s.pos.X, s.pos.Z))
			table.remove(shots, i)
		end
	end
end)

fire(Vector3.new(0, 2, 0), Vector3.new(10, 5, 0))
fire(Vector3.new(0, .1, 0), Vector3.zAxis * -20)
