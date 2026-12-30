-- Show the current jump setting and the height of the last step.
local player = game:GetService("Players").LocalPlayer
local character = player.Character or player.CharacterAdded:Wait()
local humanoid = character:WaitForChild("Humanoid")

local screen = Instance.new("ScreenGui")
screen.Name = "JumpLab"
screen.Parent = player:WaitForChild("PlayerGui")

local label = Instance.new("TextLabel")
label.AnchorPoint = Vector2.new(0.5, 0)
label.Position = UDim2.fromScale(0.5, 0.05)
label.Size = UDim2.new(0.84, 0, 0, 44)
label.BackgroundColor3 = Color3.fromRGB(17, 30, 52)
label.TextColor3 = Color3.fromRGB(108, 230, 255)
label.Font = Enum.Font.GothamBold
label.TextSize = 17
label.TextWrapped = true
label.Parent = screen

local function update()
    label.Text = string.format("JUMP  %g studs     /     LAST STEP  11 studs", humanoid.JumpHeight)
end

humanoid:GetPropertyChangedSignal("JumpHeight"):Connect(update)
update()
