-- SPDX-License-Identifier: GPL-3.0-only
-- Test-only server script. Use in an unsaved Studio copy with two clients.
-- No account queries, asset loading, publication, game mutations or player IDs.
if not game or not Instance then return end
local RunService = game:GetService("RunService")
if not RunService:IsStudio() or not RunService:IsServer() then return end

local Players = game:GetService("Players")
local expectedGuides = 1
-- Optional, only in your private copy. Set to a chosen accessory's numeric ID.
local expectedAccessory = nil
local deadline = time() + 45

local function liveHumanoid(model)
    if not model or not model:IsA("Model") or not model:IsDescendantOf(workspace) then return nil end
    local h = model:FindFirstChildOfClass("Humanoid")
    local root = model:FindFirstChild("HumanoidRootPart")
    if h and h.Health > 0 and root and root:IsA("BasePart") then return h end
    return nil
end

local function inspectScene()
    local players = Players:GetPlayers()
    if #players ~= 2 then return "expected two connected players" end
    local a, b = players[1].Character, players[2].Character
    if not liveHumanoid(a) or not liveHumanoid(b) or a == b then
        return "expected two distinct live characters"
    end
    if Players:GetPlayerFromCharacter(a) ~= players[1] or Players:GetPlayerFromCharacter(b) ~= players[2] then
        return "character ownership mismatch"
    end

    local foundSpawn = false
    local seat = nil
    local guides = {}
    local matched = expectedAccessory == nil
    local unavailable = false
    for _, child in ipairs(workspace:GetChildren()) do
        if child:IsA("SpawnLocation") and child.Enabled and child.Neutral then
            foundSpawn = true
        elseif child:IsA("Seat") and not child.Disabled then
            seat = seat or child
        elseif child:IsA("Model") and not Players:GetPlayerFromCharacter(child) then
            local h = liveHumanoid(child)
            if h and h.RigType == Enum.HumanoidRigType.R15 then
                table.insert(guides, h)
                if not matched then
                    local ok, description = pcall(function() return h:GetAppliedDescription() end)
                    if ok and description then
                        local read, items = pcall(function() return description:GetAccessories(true) end)
                        description:Destroy()
                        if read and type(items) == "table" then
                            for _, item in ipairs(items) do
                                if item.AssetId == expectedAccessory then matched = true end
                            end
                        else
                            unavailable = true
                        end
                    else
                        unavailable = true
                    end
                end
            end
        end
    end
    if not foundSpawn then return "missing neutral enabled spawn" end
    if not seat then return "missing enabled seat" end
    if #guides ~= expectedGuides then return "unexpected number of live R15 NPCs" end
    if not matched and unavailable then return "accessory description unavailable" end
    if not matched then return "accessory missing from applied NPC description" end
    return nil, seat, players[1], players[2]
end

local reason, seat, left, right
repeat
    reason, seat, left, right = inspectScene()
    if not reason then break end
    task.wait(0.25)
until time() >= deadline
if reason then error("BloodStudio server check failed: " .. reason) end
print("BloodStudio server check passed: two players, spawn, seat and R15 NPC count")
if expectedAccessory then print("BloodStudio applied accessory ID matched") end

-- Do not move the characters. Observe two different people using the same seat.
local first = nil
local released = false
local finish = time() + 90
while time() < finish do
    -- Each sample must still refer to the same pair, in either roster order.
    local roster = Players:GetPlayers()
    if #roster ~= 2 or not ((roster[1] == left and roster[2] == right)
        or (roster[1] == right and roster[2] == left)) then
        warn("BloodStudio seat handoff inconclusive: clients changed")
        return
    end
    if seat.Disabled or seat.Parent ~= workspace then
        warn("BloodStudio seat handoff inconclusive: seat unavailable")
        return
    end
    local occupant = seat.Occupant
    if not occupant then
        if first then released = true end
    elseif occupant.SeatPart == seat and occupant.Parent and occupant.Parent:IsA("Model") then
        local player = Players:GetPlayerFromCharacter(occupant.Parent)
        local valid = (player == left or player == right) and player.Character == occupant.Parent
            and liveHumanoid(player.Character) == occupant
        if valid and not first then
            first = player
            print("BloodStudio seat occupied. Stand up and let the other player sit.")
        elseif released and valid and player ~= first then
            print("BloodStudio seat handoff passed")
            return
        end
    end
    task.wait(0.1)
end
warn("BloodStudio seat handoff not observed within 90 seconds")
