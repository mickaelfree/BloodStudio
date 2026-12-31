local TweenService = game:GetService("TweenService")
local lift = script.Parent
local info = TweenInfo.new(2, Enum.EasingStyle.Sine, Enum.EasingDirection.InOut, -1, true)
TweenService:Create(lift, info, { CFrame = lift.CFrame + Vector3.new(0, 10, 0) }):Play()
