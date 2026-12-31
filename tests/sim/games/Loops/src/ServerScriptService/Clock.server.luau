local seconds = 0
while true do
	task.wait(1)
	seconds += 1
	workspace:SetAttribute("Seconds", seconds)
	if seconds == 600 then print("ten minutes", workspace:GetAttribute("Alive") > 590) end
end
