local Run = game:GetService("RunService")
local Tweens = game:GetService("TweenService")
local drawn = 0
Run.RenderStepped:Connect(function() drawn += 1 end)
local value = Instance.new("NumberValue")
local other = Instance.new("NumberValue")
Tweens:Create(other, TweenInfo.new(0.5, Enum.EasingStyle.Linear), { Value = 10 }):Play()
task.spawn(function()
	while true do
		Run.RenderStepped:Wait()
		Tweens:Create(value, TweenInfo.new(0.2), { Value = value.Value + 1 }):Play()
	end
end)
task.delay(1.001, function() print("drawn", drawn, "other", other.Value) end)
