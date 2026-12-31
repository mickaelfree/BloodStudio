local total = 0
game:GetService("RunService").Heartbeat:Connect(function(dt)
	total += dt
	workspace:SetAttribute("Alive", math.floor(total + 0.5))
end)
