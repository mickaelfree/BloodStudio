local floors = { 0, 12, 24 }
local cabin = Instance.new("Part")
cabin.Name = "Cabine"; cabin.Position = Vector3.new(0, floors[1], 0); cabin.Parent = workspace
local queue: { number } = {}
local running = false

local function go()
	if running then return end
	running = true
	while #queue > 0 do
		local target = floors[table.remove(queue, 1)]
		local y = cabin.Position.Y
		local dir = math.sign(target - y)
		while math.abs(target - y) > 0.01 do
			y += dir * math.min(6, math.abs(target - y))
			cabin.Position = Vector3.new(0, y, 0)
			task.wait(0.1)
		end
	end
	running = false
end

for _, f in { 3, 2, 1, 1 } do
	table.insert(queue, f)
	task.spawn(go)
end
task.wait(3)
print(running, #queue)
