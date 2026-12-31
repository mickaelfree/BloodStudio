-- Every way to put a picture in an element, with the invented files of main.blood.
local gui = Instance.new("ScreenGui")
gui.Name, gui.IgnoreGuiInset = "Pictures", true
local function picture(name, x, y, w, h, file, props)
	local item = Instance.new(props and props.Click and "ImageButton" or "ImageLabel")
	item.Name, item.Position, item.Size, item.Image = name, UDim2.fromOffset(x, y), UDim2.fromOffset(w, h), "rbxassetid://" .. file
	item.BackgroundColor3, item.BorderSizePixel = Color3.fromRGB(24, 28, 38), 0
	for key, value in props or {} do if key ~= "Click" then item[key] = value end end
	item.Parent = gui
	local label = Instance.new("TextLabel")
	label.Text, label.TextSize, label.TextColor3, label.BackgroundTransparency = name, 16, Color3.new(1, 1, 1), 1
	label.TextStrokeTransparency = 0.4
	label.Position, label.Size, label.Parent = UDim2.fromOffset(x, y + h + 2), UDim2.fromOffset(w, 18), gui
	return item
end
local left, right = Vector2.new(0, 0), Vector2.new(64, 0)
local cell = Vector2.new(64, 64)
-- Too thin for its borders: some pieces have no pixel. The others still show.
picture("Thin", 4, 20, 1, 100, 1, { ScaleType = Enum.ScaleType.Slice, SliceCenter = Rect.new(16, 16, 32, 32) })
picture("Stretch", 20, 20, 170, 100, 4)
picture("Fit", 210, 20, 170, 100, 4, { ScaleType = Enum.ScaleType.Fit })
picture("Crop", 400, 20, 170, 100, 4, { ScaleType = Enum.ScaleType.Crop })
picture("Tile", 590, 20, 170, 100, 3, { ScaleType = Enum.ScaleType.Tile, TileSize = UDim2.fromOffset(32, 32) })
picture("Slice", 20, 160, 360, 100, 1, { ScaleType = Enum.ScaleType.Slice, SliceCenter = Rect.new(16, 16, 32, 32), BackgroundTransparency = 1 })
picture("SliceScale", 400, 160, 170, 100, 1, { ScaleType = Enum.ScaleType.Slice, SliceCenter = Rect.new(16, 16, 32, 32), SliceScale = 0.5, BackgroundTransparency = 1 })
picture("Pixelated", 590, 160, 100, 100, 3, { ResampleMode = Enum.ResamplerMode.Pixelated })
local arrow = picture("Arrow", 20, 300, 80, 80, 2, { ImageRectOffset = left, ImageRectSize = cell })
picture("Turned", 120, 300, 80, 80, 2, { ImageRectOffset = Vector2.new(64, 0), ImageRectSize = Vector2.new(-64, 64) })
local coin = picture("Coin", 220, 300, 80, 80, 2, { ImageRectOffset = right, ImageRectSize = cell, BackgroundTransparency = 1, Click = true })
picture("Red", 320, 300, 80, 80, 2, { ImageRectOffset = left, ImageRectSize = cell, ImageColor3 = Color3.fromRGB(240, 70, 60) })
picture("Half", 420, 300, 80, 80, 2, { ImageRectOffset = right, ImageRectSize = cell, ImageTransparency = 0.5 })
local round = picture("Round", 520, 300, 80, 80, 4, { ScaleType = Enum.ScaleType.Crop })
Instance.new("UICorner", round).CornerRadius = UDim.new(0.5, 0)
picture("Decal", 620, 300, 80, 80, 5, { ScaleType = Enum.ScaleType.Fit })
picture("Absent", 20, 420, 80, 80, 6)
picture("Damaged", 120, 420, 80, 80, 7)
coin.Activated:Connect(function()
	arrow.ImageColor3 = Color3.fromRGB(80, 220, 120)
	arrow.ImageRectOffset = right
	print("coin")
end)
gui.Parent = game:GetService("Players").LocalPlayer:WaitForChild("PlayerGui")
