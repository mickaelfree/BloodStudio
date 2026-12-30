-- SPDX-License-Identifier: GPL-3.0-only
-- ServerScriptService.Main. A player joins through Roblox's own spawn system.
-- This additional R15 is a non-player character created at runtime.
if not Instance or not CFrame then
    print("R15 preview requires Roblox Studio. Use Test (F5) on the saved copy.")
    return
end

local Players = game:GetService("Players")
local function createGuide(name, ground, facing, jacket)
    local description = Instance.new("HumanoidDescription")
    description.TorsoColor = jacket
    description.LeftLegColor = Color3.fromRGB(28, 54, 91)
    description.RightLegColor = description.LeftLegColor
    description.HeadColor = Color3.fromRGB(210, 149, 101)
    description.LeftArmColor = description.HeadColor
    description.RightArmColor = description.HeadColor
    local ok, rig = pcall(function()
        return Players:CreateHumanoidModelFromDescriptionAsync(description, Enum.HumanoidRigType.R15)
    end)
    description:Destroy()
    if not ok or not rig then
        warn("Roblox could not create the R15 guide", name)
        return
    end
    local root = rig:FindFirstChild("HumanoidRootPart")
    local humanoid = rig:FindFirstChildOfClass("Humanoid")
    if not root or not humanoid then
        rig:Destroy()
        warn("Incomplete character", name)
        return
    end
    rig.Name = name
    humanoid.DisplayName = name
    root.Anchored = true
    local center = ground + Vector3.new(0, humanoid.HipHeight + root.Size.Y / 2, 0)
    local goal = CFrame.lookAt(center, center + facing)
    rig:PivotTo(goal * root.CFrame:ToObjectSpace(rig:GetPivot()))
    rig.Parent = workspace
    return rig
end

local pad = workspace:FindFirstChildWhichIsA("SpawnLocation")
local floor = pad or workspace:FindFirstChildWhichIsA("BasePart")
local top = Vector3.zero
if floor then
    top = floor.Position + Vector3.new(0, floor.Size.Y / 2, 0)
end
local spot = top + Vector3.new(-5, 0, 0)
-- The pad often sits slightly above the ground. Ignore characters and look
-- only for support from the saved scene's anchored, direct children.
local surfaces = {}
for _, item in ipairs(workspace:GetChildren()) do
    if item:IsA("BasePart") and item.Anchored and item.CanCollide then
        table.insert(surfaces, item)
    end
end
local params = RaycastParams.new()
params.FilterType = Enum.RaycastFilterType.Include
params.FilterDescendantsInstances = surfaces
local ground = workspace:Raycast(spot + Vector3.new(0, 1, 0), Vector3.new(0, -17, 0), params)
if ground then spot = ground.Position end
createGuide("Guide", spot, Vector3.new(1, 0, 0.3), Color3.fromRGB(35, 155, 176))
