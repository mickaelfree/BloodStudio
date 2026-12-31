-- An invented game: a bar at the bottom, a shop, a bag and a window in the middle.
local player = game:GetService("Players").LocalPlayer
local gui = Instance.new("ScreenGui")
gui.Name, gui.IgnoreGuiInset, gui.ResetOnSpawn = "Screens", true, false
local dark, panel, blue, green, gold = Color3.fromRGB(24, 28, 38), Color3.fromRGB(40, 46, 62), Color3.fromRGB(64, 128, 240), Color3.fromRGB(56, 170, 96), Color3.fromRGB(255, 206, 84)
local white = Color3.new(1, 1, 1)
local function new(class, parent, props)
	local item = Instance.new(class)
	if item:IsA("GuiObject") then item.BorderSizePixel = 0 item.BackgroundColor3 = panel end
	if item:IsA("TextLabel") or item:IsA("TextButton") or item:IsA("TextBox") then item.TextColor3, item.TextSize, item.Font = white, 18, Enum.Font.Gotham end
	for key, value in props do item[key] = value end
	item.Parent = parent
	return item
end
local function round(item, size) new("UICorner", item, { CornerRadius = UDim.new(0, size) }) end
local coins, bag = 120, {}

-- Bottom bar
local bar = new("Frame", gui, { Name = "Bar", AnchorPoint = Vector2.new(0.5, 1), Position = UDim2.new(0.5, 0, 1, -16), Size = UDim2.new(0, 560, 0, 72), BackgroundColor3 = dark, BackgroundTransparency = 0.2, ZIndex = 5 })
round(bar, 18)
new("UIListLayout", bar, { FillDirection = Enum.FillDirection.Horizontal, Padding = UDim.new(0, 12), HorizontalAlignment = Enum.HorizontalAlignment.Center, VerticalAlignment = Enum.VerticalAlignment.Center, SortOrder = Enum.SortOrder.LayoutOrder })
local function tab(order, text, color)
	local b = new("TextButton", bar, { Name = text, Text = text, LayoutOrder = order, Size = UDim2.new(0, 120, 0, 48), BackgroundColor3 = color, Font = Enum.Font.GothamBold })
	round(b, 12)
	return b
end
local shopTab, bagTab, helpTab = tab(1, "Boutique", blue), tab(2, "Sac", blue), tab(3, "Aide", blue)
local purse = new("TextLabel", bar, { Name = "Purse", LayoutOrder = 4, Size = UDim2.new(0, 120, 0, 48), Text = "120 pièces", TextColor3 = gold, BackgroundTransparency = 1, Font = Enum.Font.GothamBold })

local clock = new("TextLabel", gui, { Name = "Clock", AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -16, 0, 16), Size = UDim2.new(0, 110, 0, 34), Text = "Manche 0", TextStrokeTransparency = 0.3, BackgroundTransparency = 1, TextXAlignment = Enum.TextXAlignment.Right })

-- Shop: a list that scrolls
local shop = new("Frame", gui, { Name = "Shop", Position = UDim2.new(0, 24, 0.5, -40), AnchorPoint = Vector2.new(0, 0.5), Size = UDim2.new(0.42, 0, 0.68, 0), BackgroundColor3 = dark, Visible = false })
round(shop, 14)
new("UIStroke", shop, { Color = blue, Thickness = 3 })
new("TextLabel", shop, { Name = "Title", Size = UDim2.new(1, 0, 0, 52), Text = "Boutique du village", TextScaled = true, BackgroundTransparency = 1, Font = Enum.Font.GothamBold })
local list = new("ScrollingFrame", shop, { Name = "List", Position = UDim2.new(0, 12, 0, 60), Size = UDim2.new(1, -24, 1, -72), BackgroundTransparency = 1, CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 8 })
new("UIListLayout", list, { Padding = UDim.new(0, 8), SortOrder = Enum.SortOrder.LayoutOrder })
local cells
for i, ware in { { "Lanterne", 30 }, { "Corde", 15 }, { "Boussole", 60 }, { "Tente", 90 }, { "Gourde", 10 }, { "Carte ancienne", 45 }, { "Bottes de marche", 80 }, { "Cerf-volant", 25 } } do
	local row = new("Frame", list, { Name = "Row" .. i, LayoutOrder = i, Size = UDim2.new(1, -14, 0, 64) })
	round(row, 10)
	new("ImageLabel", row, { Name = "Icon" .. i, Image = "rbxassetid://" .. i, Position = UDim2.new(0, 8, 0, 8), Size = UDim2.new(0, 48, 0, 48) })
	new("TextLabel", row, { Name = "Label", Position = UDim2.new(0, 66, 0, 0), Size = UDim2.new(1, -176, 1, 0), Text = ware[1], TextXAlignment = Enum.TextXAlignment.Left, TextTruncate = Enum.TextTruncate.AtEnd, BackgroundTransparency = 1 })
	local buy = new("TextButton", row, { Name = "Buy", AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, -8, 0.5, 0), Size = UDim2.new(0, 96, 0, 40), Text = "Prix " .. ware[2], BackgroundColor3 = green })
	round(buy, 8)
	buy.Activated:Connect(function()
		if coins < ware[2] then buy.Text = "Trop cher" return end
		coins -= ware[2]
		purse.Text = coins .. " pièces"
		table.insert(bag, ware[1])
		cells[#bag].Text = ware[1]
		cells[#bag].BackgroundColor3 = gold
		cells[#bag].TextColor3 = dark
	end)
end

-- Bag: a grid
local sack = new("Frame", gui, { Name = "Sack", AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, -24, 0.5, -40), Size = UDim2.new(0.42, 0, 0.6, 0), BackgroundColor3 = dark, Visible = false })
round(sack, 14)
new("UIPadding", sack, { PaddingTop = UDim.new(0, 14), PaddingLeft = UDim.new(0, 14), PaddingRight = UDim.new(0, 14), PaddingBottom = UDim.new(0, 14) })
new("UIGridLayout", sack, { CellSize = UDim2.new(0.25, -8, 0.333, -8), CellPadding = UDim2.new(0, 8, 0, 8), SortOrder = Enum.SortOrder.LayoutOrder })
cells = {}
for i = 1, 12 do
	cells[i] = new("TextLabel", sack, { Name = "Cell" .. i, LayoutOrder = i, Text = "", TextWrapped = true, TextSize = 14 })
	round(cells[i], 8)
end

-- A window in the middle, over everything
local help = new("Frame", gui, { Name = "Help", AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.new(0.5, 0, 0.5, 0), Size = UDim2.new(0.5, 0, 0.5, 0), BackgroundColor3 = Color3.fromRGB(245, 245, 250), Visible = false, ZIndex = 10 })
round(help, 20)
new("UISizeConstraint", help, { MaxSize = Vector2.new(460, 300) })
new("TextLabel", help, { Name = "Text", ZIndex = 11, Position = UDim2.new(0, 24, 0, 20), Size = UDim2.new(1, -48, 1, -140), Text = "Ramassez des pièces, achetez un objet, puis ouvrez votre sac.\nBonne route !", TextWrapped = true, TextColor3 = dark, TextXAlignment = Enum.TextXAlignment.Left, TextYAlignment = Enum.TextYAlignment.Top, BackgroundTransparency = 1 })
local name = new("TextBox", help, { Name = "Name", ZIndex = 11, AnchorPoint = Vector2.new(0.5, 1), Position = UDim2.new(0.5, 0, 1, -72), Size = UDim2.new(1, -48, 0, 36), Text = "", PlaceholderText = "Nom du campement", BackgroundColor3 = Color3.fromRGB(222, 225, 235), PlaceholderColor3 = Color3.fromRGB(90, 95, 110) })
round(name, 8)
local close = new("TextButton", help, { Name = "Close", ZIndex = 11, AnchorPoint = Vector2.new(0.5, 1), Position = UDim2.new(0.5, 0, 1, -18), Size = UDim2.new(0, 140, 0, 42), Text = "Compris", BackgroundColor3 = blue, Font = Enum.Font.GothamBold })
round(close, 21)

shopTab.Activated:Connect(function()
	shop.Visible = not shop.Visible
	print(shop.Visible and "shop open" or "shop closed")
end)
list:GetPropertyChangedSignal("CanvasPosition"):Connect(function() print("list " .. list.CanvasPosition.Y) end)
bagTab.Activated:Connect(function() sack.Visible = not sack.Visible end)
helpTab.Activated:Connect(function() help.Visible = true end)
close.Activated:Connect(function() help.Visible = false end)
name.Focused:Connect(function() print("focus") end)
gui.Parent = player:WaitForChild("PlayerGui")
local turn = 0
while true do
	task.wait(1)
	turn += 1
	clock.Text = "Manche " .. turn
end
