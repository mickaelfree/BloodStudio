if not game:IsLoaded() then game.Loaded:Wait() end
local player = game:GetService("Players").LocalPlayer
local network = game.ReplicatedStorage:WaitForChild("Network")
local buy, update = network:WaitForChild("BuyPet"), network:WaitForChild("Update")

local function build(class, props, children)
	local item = Instance.new(class)
	for key, value in props do if key ~= "Parent" then item[key] = value end end
	for _, child in children or {} do child.Parent = item end
	item.Parent = props.Parent
	return item
end
local label = build("TextLabel", { Name = "Coins", Size = UDim2.fromScale(0.2, 0.1), Text = "?", Font = Enum.Font.GothamBold }, { build("UICorner", { CornerRadius = UDim.new(0, 4) }) })
local button = build("TextButton", { Name = "Buy", Text = "Buy a cat", Position = UDim2.fromScale(0.5, 0.5), AnchorPoint = Vector2.new(0.5, 0.5) })
build("ScreenGui", { Name = "Shop", ResetOnSpawn = false, Parent = player:WaitForChild("PlayerGui") }, { label, button })
update.OnClientEvent:Connect(function(key, value)
	if key == "coins" then label.Text = value .. " coins" end
end)
local busy = false
button.Activated:Connect(function()
	if busy then return end
	busy = true
	local ok, info = buy:InvokeServer("Cat")
	button.Text = ok and "Pet " .. info or info
	busy = false
end)
