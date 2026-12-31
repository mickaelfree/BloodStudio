local Players = game:GetService("Players")
local player = Players.LocalPlayer
local hud = Instance.new("ScreenGui")
hud.Name, hud.ResetOnSpawn = "HUD", false

local function make(class, props, children)
	local o = Instance.new(class)
	local parent = props.Parent
	props.Parent = nil
	local keys = {}
	for k in props do keys[#keys + 1] = k end
	table.sort(keys)
	for _, k in keys do o[k] = props[k] end
	for _, c in children or {} do c.Parent = o end
	o.Parent = parent
	return o
end

make("Frame", {
	Parent = hud,
	Name = "Barre",
	AnchorPoint = Vector2.new(0.5, 1),
	Position = UDim2.new(0.5, 0, 1, -20),
	Size = UDim2.fromOffset(300, 24),
}, {
	make("UICorner", { CornerRadius = UDim.new(0, 8) }),
	make("TextLabel", { Name = "Vie", Text = "100 / 100 ❤", Font = Enum.Font.GothamBold }),
})
hud.Parent = player.PlayerGui

local label = hud.Barre.Vie
player:GetAttributeChangedSignal("Vie"):Connect(function()
	local v = player:GetAttribute("Vie")
	label.Text = ("%d / 100 %s"):format(v, v > 30 and "❤" or "💔")
end)
player:SetAttribute("Vie", 80)
player:SetAttribute("Vie", 20)
