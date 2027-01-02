-- A game on a picture of 496 x 279 points, drawn again at each image: a sky, a hill, a ball.
local assets = game:GetService("AssetService")
local encoding = game:GetService("EncodingService")
local run = game:GetService("RunService")
local player = game:GetService("Players").LocalPlayer
local caught = game:GetService("ReplicatedStorage"):WaitForChild("Caught")
local WIDTH, HEIGHT = 496, 279
local SIZE = Vector2.new(WIDTH, HEIGHT)

local screen = assets:CreateEditableImage({ Size = SIZE })
local gui = Instance.new("ScreenGui")
gui.Name = "Jeu"
local view = Instance.new("ImageLabel")
view.Name = "View"
view.Size = UDim2.fromScale(0.8, 0.8)
view.Position = UDim2.fromScale(0.1, 0.1)
view.BackgroundTransparency = 1
view.ImageContent = Content.fromObject(screen)
view.Parent = gui
local button = Instance.new("TextButton")
button.Name = "Catch"
button.Text = "Attraper"
button.Size = UDim2.fromOffset(200, 50)
button.Position = UDim2.new(0.5, -100, 1, -60)
button.Parent = gui
local told = Instance.new("TextLabel")
told.Name = "Told"
told.Text = ""
told.Size = UDim2.fromOffset(400, 40)
told.Parent = gui
gui.Parent = player:WaitForChild("PlayerGui")

-- The same picture on a wall of the place.
local board = Instance.new("SurfaceGui")
board.Name = "Tele"
board.Face = Enum.NormalId.Back
board.CanvasSize = SIZE
board.Adornee = workspace:WaitForChild("Wall")
local onWall = view:Clone()
onWall.Size, onWall.Position = UDim2.fromScale(1, 1), UDim2.new()
onWall.ImageContent = Content.fromObject(screen)
onWall.Parent = board
board.Parent = player.PlayerGui

-- A star of 8 x 8 points, one letter for each, in Base64 as a game stores its drawings.
local letters = encoding:Base64Decode(buffer.fromstring("Li4ud3cuLi4uLi53dy4uLnd3d3d3d3d3Lnd3d3d3dy4uLnd3d3cuLi53d3d3d3cuLnd3Li53dy53dy4uLi53dw=="))
local star = assets:CreateEditableImage({ Size = Vector2.new(8, 8) })
for i = 0, 63 do
	if buffer.readu8(letters, i) == string.byte("w") then star:DrawRectangle(Vector2.new(i % 8, i // 8), Vector2.one, Color3.fromRGB(255, 240, 150), 0) end
end

-- The sky and the hill do not move: they are kept whole.
local still = buffer.create(WIDTH * HEIGHT * 4)
for y = 0, HEIGHT - 1 do
	for x = 0, WIDTH - 1 do
		local hill = y > 200 + math.sin(x / 50) * 20
		local color = hill and 0xff3c8c28 or 0xff000000 + (255 - y // 2) * 65536 + (90 + y // 2) * 256 + 40
		buffer.writeu32(still, (y * WIDTH + x) * 4, color)
	end
end

local frames = 0
run.RenderStepped:Connect(function()
	frames += 1
	screen:WritePixelsBuffer(Vector2.zero, SIZE, still)
	local x = 248 + math.cos(frames / 30) * 200
	for i = 0, 5 do screen:DrawImage(Vector2.new(40 + i * 80, 20 + i % 2 * 24), star) end
	screen:DrawCircle(Vector2.new(x, 140), 24, Color3.fromRGB(230, 60, 50))
	screen:DrawLine(Vector2.new(248, 278), Vector2.new(x, 140), Color3.new(1, 1, 1))
	if frames == 30 then
		local point = screen:ReadPixelsBuffer(Vector2.new(math.floor(x + 0.5), 140), Vector2.one)
		told.Text = "ballon " .. buffer.readu8(point, 0) .. " " .. buffer.readu8(point, 1) .. " " .. buffer.readu8(point, 2)
	end
end)
button.Activated:Connect(function() caught:FireServer() end)
