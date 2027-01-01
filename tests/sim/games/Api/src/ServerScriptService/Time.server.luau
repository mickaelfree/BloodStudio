local TweenService = game:GetService("TweenService")
local start = os.clock()
local dt = task.wait(0.5)
assert(math.abs(dt - 0.5) < 1e-6 and math.abs(os.clock() - start - 0.5) < 1e-6)
local order = {}
task.defer(function() table.insert(order, "defer") end)
task.spawn(function() table.insert(order, "spawn") task.wait() table.insert(order, "next") end)
table.insert(order, "main")
task.wait(0.1)
assert(table.concat(order, " ") == "spawn main defer next")
local ran = false
local job = task.delay(0.1, function() ran = true end)
task.cancel(job)
task.wait(0.2)
assert(not ran)

local part = Instance.new("Part")
part.Position = Vector3.zero
local tween = TweenService:Create(part, TweenInfo.new(1, Enum.EasingStyle.Linear), { Position = Vector3.new(10, 0, 0), Transparency = 1 })
tween:Play()
task.wait(0.55)
assert(part.Position.X > 3 and part.Position.X < 7)
assert(tween.Completed:Wait() == Enum.PlaybackState.Completed and part.Position == Vector3.new(10, 0, 0) and part.Transparency == 1)
assert(TweenService:GetValue(0.5, Enum.EasingStyle.Quad, Enum.EasingDirection.In) == 0.25)
assert(not pcall(TweenService.Create, TweenService, part, TweenInfo.new(1), { Position = 5 }))
part.Parent = workspace
game:GetService("Debris"):AddItem(part, 0.3)
task.wait(0.4)
assert(part.Parent == nil)

local beats, total = 0, 0
local link
link = game:GetService("RunService").Heartbeat:Connect(function(step)
	beats += 1
	total += step
	if beats == 15 then link:Disconnect() end
end)
task.wait(1)
-- Sixty a second: https://create.roblox.com/docs/performance-optimization/identify#server-compute
assert(beats == 15 and math.abs(total - 0.25) < 0.05 and not link.Connected)
local routine = coroutine.wrap(function() task.wait(0.1) print("wrapped") end)
routine()
script.Name = "Clock"
script:Destroy()
task.wait(0.1)
print("a destroyed script must stop")
