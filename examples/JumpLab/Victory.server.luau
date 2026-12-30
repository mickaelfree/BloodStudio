-- Flash the finish platform when a player lands.
local finish = workspace:WaitForChild("Finish")
local orange = finish.Color
local flashing = false

finish.Touched:Connect(function(hit)
    local character = hit.Parent
    if flashing or not character or not character:FindFirstChildOfClass("Humanoid") then
        return
    end

    flashing = true
    finish.Color = Color3.fromRGB(84, 255, 170)
    task.wait(2)
    finish.Color = orange
    flashing = false
end)
