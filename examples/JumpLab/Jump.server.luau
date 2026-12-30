-- Jump Lab  /  Reach the orange platform
local Players = game:GetService("Players")

-- The final ledge is 11 studs above the blue step.
local JUMP_HEIGHT = 8

local function tuneJump(character)
    local humanoid = character:WaitForChild("Humanoid")
    humanoid.UseJumpPower = false
    humanoid.JumpHeight = JUMP_HEIGHT
end

local function onPlayer(player)
    player.CharacterAdded:Connect(tuneJump)
    if player.Character then
        tuneJump(player.Character)
    end
end

Players.PlayerAdded:Connect(onPlayer)
for _, player in Players:GetPlayers() do
    onPlayer(player)
end
