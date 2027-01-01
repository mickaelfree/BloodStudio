-- A script that waits for an image, then starts a Tween or connects a function,
-- must not take this image away from the others.
local Run = game:GetService("RunService")
local Tweens = game:GetService("TweenService")
local beats, sum, before, late = 0, 0, 0, 0
Run.Stepped:Connect(function() before += 1 end)
Run.Heartbeat:Connect(function(dt)
	beats += 1
	sum += dt
end)
local box = Instance.new("Part")
box.Anchored = true
box.Parent = workspace
local other = box:Clone()
other.Parent = workspace
Tweens:Create(other, TweenInfo.new(1, Enum.EasingStyle.Linear), { Transparency = 1 }):Play()
task.spawn(function()
	while true do
		Run.Heartbeat:Wait()
		Tweens:Create(box, TweenInfo.new(0.2), { Transparency = math.random() }):Play()
		-- New in this image: it is called from the next one.
		local at = os.clock()
		local link
		link = Run.Heartbeat:Connect(function()
			if os.clock() == at then late += 1 end
			link:Disconnect()
		end)
	end
end)
task.delay(2.001, function()
	print("beats", beats, "stepped", before, "sum", math.round(sum * 1000) / 1000, "other", other.Transparency, "same image", late)
end)
