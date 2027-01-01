-- SPDX-License-Identifier: GPL-3.0-only
-- Joined to the program of the game, just before it runs: it sees the engine.
-- Expected numbers come from the Roblox documentation, computed by hand.
;(function()
local function resize(w, h)
	screen = vec2(w, h)
	local camera = workspaceItem.CurrentCamera
	put(camera, dataOf(camera), "ViewportSize", screen)
end
local function wheel(name, id, notches)
	local item = numbered[id]
	return item ~= nil and __wheel(players:FindFirstChild(name), item, notches)
end
local sent, problems, checksDone = {}, 0, 0
local function fail(what) problems += 1 rawPrint("FAIL " .. what) end
local function ok(value, what) checksDone += 1 if not value then fail(what) end end
local function pull()
	local lines = __gui()
	for _, line in lines do
		rawPrint(line)
		local c = split(line, "\t")
		local id = tonumber(c[2])
		if string.sub(c[1], 1, 1) == "b" or c[1] == "unboard" then continue end
		if c[1] == "gone" then
			ok(sent[id] ~= nil and #c == 2, "gone without a face: " .. line)
			sent[id] = nil
		else
			ok(#c == (c[8] == "image" and 60 or 46), "a gui line has 46 cells, or 60, got " .. #c .. ": " .. line)
			sent[id] = c
		end
	end
	return lines
end
local function lineOf(item) return sent[1000000000 + item[1].born * 4] end
local function at(item, x, y, w, h)
	local c = lineOf(item)
	if not c then return fail(item.Name .. " is not on screen") end
	local got = { tonumber(c[21]), tonumber(c[22]), tonumber(c[23]), tonumber(c[24]) }
	local good = true
	for i, v in { x, y, w, h } do good = good and math.abs(got[i] - v) < 0.02 end
	ok(good, string.format("%s: expected %g %g %g %g, got %g %g %g %g", item.Name, x, y, w, h, got[1], got[2], got[3], got[4]))
end
local function seen(item, x, y, w, h)
	local c = lineOf(item)
	ok(c and tonumber(c[4]) == x and tonumber(c[5]) == y and tonumber(c[6]) == w and tonumber(c[7]) == h, item.Name .. ": wrong visible part " .. (c and table.concat(c, " ", 4, 7) or "none"))
end
local function hidden(item) ok(lineOf(item) == nil, item.Name .. " should not be on screen") end
local gui
local function new(class, props, parent)
	local item = Instance.new(class)
	if item[1].info.is.GuiObject then item.BorderSizePixel = 0 end
	for key, value in props do if key ~= "Name" then item[key] = value end end
	item.Name = props.Name or class
	item.Parent = parent
	return item
end
local function px(w, h) return UDim2.new(0, w, 0, h) end
local function screen(props)
	if gui then gui:Destroy() end
	local all = { IgnoreGuiInset = true, Name = "Case" }
	for key, value in props or {} do all[key] = value end
	gui = new("ScreenGui", all, players:FindFirstChild("Ana"):FindFirstChildOfClass("PlayerGui"))
	return gui
end
local cases = {}

function cases.places()
	local s = screen()
	local a = new("Frame", { Name = "a", Size = UDim2.new(0.5, 10, 0.25, -20), Position = UDim2.new(0.5, 0, 1, -8), AnchorPoint = Vector2.new(0.5, 1) }, s)
	local b = new("Frame", { Name = "b", Size = UDim2.new(1, 0, 0, 10), Position = UDim2.new(0, 5, 0.5, 0) }, a)
	local square = new("Frame", { Name = "square", Size = UDim2.new(0.1, 0, 0.5, 0), SizeConstraint = Enum.SizeConstraint.RelativeXX }, s)
	pull()
	at(a, 640 - 325, 720 - 8 - 160, 650, 160)
	at(b, 320, 632, 650, 10)
	at(square, 0, 0, 128, 640)
	ok(b.AbsolutePosition == Vector2.new(320, 632 - 58) and b.AbsoluteSize == Vector2.new(650, 10), "AbsolutePosition starts under the top bar")
	s.IgnoreGuiInset = false
	pull()
	at(square, 0, 58, 128, 640)
	at(a, 315, 720 - 8 - (662 * 0.25 - 20), 650, 662 * 0.25 - 20)
	s.Enabled = false
	pull()
	hidden(a)
	s.Enabled = true
	pull()
	at(square, 0, 58, 128, 640)
end

function cases.newGrid()
	local bag = new("Frame", { Size = px(100, 100) }, screen())
	new("UIGridLayout", { CellSize = px(50, 50), CellPadding = px(0, 0) }, bag)
	local cells = {}
	for i = 1, 3 do cells[i] = new("Frame", { Name = "cell" .. i, LayoutOrder = i }, bag) end
	pull()
	at(cells[2], 50, 0, 50, 50)
	at(cells[3], 0, 50, 50, 50)
end

function cases.visible()
	local s = screen()
	local top = new("Frame", { Name = "top", Size = px(100, 100), BackgroundTransparency = 1 }, s)
	local label = new("TextLabel", { Name = "label", Size = px(50, 20), Text = "a\tb\\c\nd", BackgroundTransparency = 1 }, top)
	local ghost = new("TextButton", { Name = "ghost", Size = px(50, 20), Text = "", BackgroundTransparency = 1 }, top)
	pull()
	hidden(top)
	ok(lineOf(label)[20] == "a\\tb\\\\c\\nd", "escaped text: " .. lineOf(label)[20])
	ok(lineOf(label)[8] == "text" and lineOf(label)[19] == "0", "kind of a label")
	ok(lineOf(ghost)[8] == "button" and lineOf(ghost)[19] == "1" and lineOf(ghost)[12] == "1", "an invisible button can be clicked")
	top.Visible = false
	ok(#pull() == 2, "two elements left")
	label.Text = "new"
	ok(#pull() == 0, "a hidden text changes nothing")
	top.Visible = true
	pull()
	ok(lineOf(label)[20] == "new", "the text changed while hidden")
	label.Text = ""
	ok(#pull() == 1, "an empty text leaves")
	hidden(label)
	label.Text = "back"
	pull()
	ok(lineOf(label) and lineOf(label)[20] == "back", "the text is back")
end

function cases.clips()
	local s = screen()
	local window = new("Frame", { Name = "window", Size = px(100, 100), Position = px(10, 10), ClipsDescendants = true }, s)
	local half = new("Frame", { Name = "half", Size = px(100, 50), Position = px(60, 80) }, window)
	local out = new("Frame", { Name = "out", Size = px(10, 10), Position = px(100, 0) }, window)
	local inner = new("Frame", { Name = "inner", Size = px(10, 100), Position = px(0, 0) }, half)
	pull()
	at(half, 70, 90, 100, 50)
	seen(half, 70, 90, 40, 20)
	seen(inner, 70, 90, 10, 20)
	hidden(out)
	window.ClipsDescendants = false
	pull()
	seen(half, 70, 90, 100, 50)
	at(out, 110, 10, 10, 10)
end

function cases.order()
	local s = screen()
	local function rank(item) return tonumber(lineOf(item)[3]) end
	local a = new("Frame", { Name = "a", Size = px(9, 9), ZIndex = 2 }, s)
	local child = new("Frame", { Name = "child", Size = px(9, 9), ZIndex = 1 }, a)
	local b = new("Frame", { Name = "b", Size = px(9, 9), ZIndex = 1 }, s)
	local c = new("Frame", { Name = "c", Size = px(9, 9), ZIndex = 2 }, s)
	pull()
	ok(rank(b) < rank(a) and rank(a) < rank(child) and rank(child) < rank(c), "siblings")
	local d = new("Frame", { Name = "d", Size = px(9, 9) }, a)
	ok(#pull() == 1 and rank(child) < rank(d) and rank(d) < rank(c), "one more element sends one line")
	b.ZIndex = 3
	ok(#pull() == 1 and rank(b) > rank(c), "to the front")
	s.ZIndexBehavior = Enum.ZIndexBehavior.Global
	pull()
	ok(rank(child) < rank(a) and rank(d) < rank(a) and rank(c) < rank(b), "global order")
	local over = new("ScreenGui", { Name = "Over", DisplayOrder = -1 }, s.Parent)
	local e = new("Frame", { Name = "e", Size = px(9, 9) }, over)
	pull()
	ok(rank(e) < rank(child), "a lower screen is under")
	over.DisplayOrder = 7
	pull()
	ok(rank(e) > rank(b), "a higher screen is over")
	over:Destroy()
	pull()
	hidden(e)
end

function cases.lists()
	local s = screen()
	local bar = new("Frame", { Name = "bar", Size = px(400, 60), Position = px(100, 600) }, s)
	new("UIPadding", { PaddingLeft = UDim.new(0, 10), PaddingRight = UDim.new(0.1, 0), PaddingTop = UDim.new(0, 4) }, bar)
	local layout = new("UIListLayout", { FillDirection = Enum.FillDirection.Horizontal, HorizontalAlignment = Enum.HorizontalAlignment.Center, VerticalAlignment = Enum.VerticalAlignment.Center,
		Padding = UDim.new(0, 5), SortOrder = Enum.SortOrder.LayoutOrder }, bar)
	local two = new("Frame", { Name = "two", Size = px(100, 20), LayoutOrder = 2, Position = px(999, 999) }, bar)
	local one = new("Frame", { Name = "one", Size = UDim2.new(0, 50, 1, 0), LayoutOrder = 1 }, bar)
	pull()
	-- Inside: 110..460 wide, 604..660 high.
	at(one, 110 + (350 - 155) / 2, 604, 50, 56)
	at(two, 110 + (350 - 155) / 2 + 55, 604 + 18, 100, 20)
	ok(layout.AbsoluteContentSize == Vector2.new(155, 56), "content size")
	one.Visible = false
	pull()
	at(two, 110 + 125, 622, 100, 20)
	one.Visible = true
	layout.SortOrder = Enum.SortOrder.Name
	one.Name = "zone"
	layout.HorizontalAlignment = Enum.HorizontalAlignment.Right
	layout.VerticalAlignment = Enum.VerticalAlignment.Bottom
	pull()
	at(two, 460 - 155, 640, 100, 20)
	at(one, 410, 604, 50, 56)
	layout.Wraps, layout.FillDirection, layout.HorizontalAlignment, layout.VerticalAlignment = true, Enum.FillDirection.Horizontal, Enum.HorizontalAlignment.Left, Enum.VerticalAlignment.Top
	two.Size, one.Size = px(200, 20), px(200, 10)
	pull()
	at(two, 110, 604, 200, 20)
	at(one, 110, 629, 200, 10)
end

function cases.grids()
	local s = screen()
	local bag = new("Frame", { Name = "bag", Size = px(330, 300) }, s)
	local grid = new("UIGridLayout", { CellSize = px(100, 50), CellPadding = px(10, 6), SortOrder = Enum.SortOrder.LayoutOrder, FillDirection = Enum.FillDirection.Horizontal,
		HorizontalAlignment = Enum.HorizontalAlignment.Left, VerticalAlignment = Enum.VerticalAlignment.Top }, bag)
	local cells = {}
	for i = 1, 5 do cells[i] = new("Frame", { Name = "cell" .. i, LayoutOrder = i }, bag) end
	pull()
	-- 3 cells of 100 and 2 gaps of 10 make 320: a fourth does not fit in 330.
	at(cells[3], 220, 0, 100, 50)
	at(cells[4], 0, 56, 100, 50)
	ok(grid.AbsoluteContentSize == Vector2.new(320, 106), "grid content")
	bag.Size = px(320, 300)
	pull()
	at(cells[3], 220, 0, 100, 50)
	bag.Size = px(319, 300)
	pull()
	at(cells[3], 0, 56, 100, 50)
	grid.FillDirectionMaxCells, bag.Size = 2, px(400, 300)
	pull()
	at(cells[5], 0, 112, 100, 50)
	grid.FillDirection = Enum.FillDirection.Vertical
	pull()
	at(cells[2], 0, 56, 100, 50)
	at(cells[3], 110, 0, 100, 50)
	grid.StartCorner = Enum.StartCorner.TopRight
	pull()
	at(cells[1], 220, 0, 100, 50)
	new("UIAspectRatioConstraint", { AspectRatio = 1 }, cells[1])
	pull()
	at(cells[1], 220, 0, 50, 50)
end

function cases.limits()
	local s = screen()
	local wide = new("Frame", { Name = "wide", Size = px(300, 100) }, s)
	local ratio = new("UIAspectRatioConstraint", { AspectRatio = 2 }, wide)
	local small = new("Frame", { Name = "small", Size = UDim2.new(0.5, 0, 0.5, 0), AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.new(0.5, 0, 0.5, 0) }, s)
	new("UISizeConstraint", { MinSize = Vector2.new(0, 400), MaxSize = Vector2.new(300, 500) }, small)
	pull()
	at(wide, 0, 0, 200, 100)
	at(small, 490, 160, 300, 400)
	ratio.AspectRatio = 6
	pull()
	at(wide, 0, 0, 300, 50)
	ratio.AspectRatio, ratio.AspectType, ratio.DominantAxis = 2, Enum.AspectType.ScaleWithParentSize, Enum.DominantAxis.Width
	pull()
	at(wide, 0, 0, 300, 150)
	wide.Size = px(5000, 10)
	pull()
	at(wide, 0, 0, 1280, 640)
end

function cases.scales()
	local s = screen()
	local box = new("Frame", { Name = "box", Size = px(100, 50), Position = px(40, 40), AnchorPoint = Vector2.new(0.5, 0) }, s)
	local zoom = new("UIScale", { Scale = 2 }, box)
	local inside = new("TextLabel", { Name = "inside", Size = UDim2.new(0.5, 10, 0, 10), Position = px(5, 5), TextSize = 10 }, box)
	new("UICorner", { CornerRadius = UDim.new(0, 4) }, inside)
	local round = new("Frame", { Name = "round", Size = px(20, 10), Position = px(60, 0) }, box)
	new("UICorner", { CornerRadius = UDim.new(1, 0) }, round)
	pull()
	at(box, 40 - 100, 40, 200, 100)
	at(inside, -60 + 10, 50, 120, 20)
	ok(lineOf(inside)[17] == "20" and lineOf(inside)[18] == "8", "text and corner grow too")
	ok(lineOf(round)[18] == "10", "a corner stops at half of the short side")
	zoom.Scale = 1
	pull()
	at(inside, -5, 45, 60, 10)
	local all = new("UIScale", { Scale = 0.5 }, s)
	pull()
	at(box, 20 - 25, 20, 50, 25)
	all:Destroy()
	pull()
	at(box, -10, 40, 100, 50)
end

function cases.automatic()
	local s = screen()
	local card = new("Frame", { Name = "card", Size = px(120, 0), AutomaticSize = Enum.AutomaticSize.Y }, s)
	new("UIListLayout", { Padding = UDim.new(0, 2) }, card)
	new("UIPadding", { PaddingTop = UDim.new(0, 3), PaddingBottom = UDim.new(0, 4) }, card)
	local a = new("Frame", { Name = "a", Size = UDim2.new(1, 0, 0, 30) }, card)
	local b = new("Frame", { Name = "b", Size = UDim2.new(0.5, 0, 0, 0), AutomaticSize = Enum.AutomaticSize.Y }, card)
	new("Frame", { Name = "deep", Size = px(10, 25), Position = px(0, 5) }, b)
	local word = new("TextLabel", { Name = "word", Size = px(0, 0), Position = px(300, 0), AutomaticSize = Enum.AutomaticSize.XY, Text = "MMMM", TextSize = 20, TextWrapped = false }, s)
	pull()
	at(card, 0, 0, 120, 3 + 30 + 2 + 30 + 4)
	at(b, 0, 35, 60, 30)
	at(word, 300, 0, 4 * 0.9 / 1.211 * 20, 20)
	word.Text = "MM\nM"
	pull()
	at(word, 300, 0, 2 * 0.9 / 1.211 * 20, 40)
	a.Size = UDim2.new(1, 0, 0, 10)
	pull()
	at(card, 0, 0, 120, 49)
	word.TextWrapped, word.AutomaticSize, word.Size = true, Enum.AutomaticSize.Y, px(35, 0)
	word.Text = "MM M M"
	pull()
	at(word, 300, 0, 35, 40)
end

function cases.texts()
	local s = screen()
	local big = new("TextLabel", { Name = "big", Size = px(200, 50), Text = "MM", TextScaled = true }, s)
	local long = new("TextLabel", { Name = "long", Size = px(60, 50), Text = "MMMMMM", TextScaled = true, Position = px(0, 100) }, s)
	pull()
	ok(lineOf(big)[17] == "50" and lineOf(big)[31] == "3", "scaled to the height, got " .. lineOf(big)[17])
	-- 6 M are 4.46 times as wide as the text is high.
	ok(lineOf(long)[17] == "13", "scaled to the width, got " .. lineOf(long)[17])
	new("UITextSizeConstraint", { MaxTextSize = 20, MinTextSize = 5 }, big)
	pull()
	ok(lineOf(big)[17] == "20", "limited text")
	big.RichText, big.Text = true, "<b>A</b> &amp; <font color=\"#ff0000\">B</font><br/>C"
	pull()
	ok(lineOf(big)[20] == "A & B\\nC", "rich text: " .. lineOf(big)[20])
	big.RichText, big.Text, big.MaxVisibleGraphemes = false, "été", 2
	big.Font, big.TextXAlignment, big.TextYAlignment = Enum.Font.GothamBold, Enum.TextXAlignment.Right, Enum.TextYAlignment.Top
	pull()
	ok(lineOf(big)[20] == "ét" and lineOf(big)[32] == "700" and lineOf(big)[29] == "2" and lineOf(big)[30] == "0", "typed text")
	local field = new("TextBox", { Name = "field", Size = px(80, 20), Text = "", PlaceholderText = "Code" }, s)
	pull()
	ok(lineOf(field)[8] == "field" and lineOf(field)[20] == "Code" and lineOf(field)[13] == "179", "placeholder")
end

function cases.looks()
	local s = screen()
	local group = new("CanvasGroup", { Name = "group", Size = px(100, 100), GroupTransparency = 0.5 }, s)
	local face = new("Frame", { Name = "face", Size = px(50, 50), BackgroundColor3 = Color3.fromRGB(255, 255, 255), BackgroundTransparency = 0.5 }, group)
	new("UIGradient", { Color = ColorSequence.new(Color3.new(1, 0, 0), Color3.new(0, 0, 1)) }, face)
	new("UIStroke", { Thickness = 3, Color = Color3.fromRGB(1, 2, 3) }, face)
	local icon = new("ImageButton", { Name = "Sword\nIcon", Size = px(20, 20), Image = "rbxassetid://1", BackgroundTransparency = 1 }, s)
	local empty = new("ImageLabel", { Name = "empty", Size = px(20, 20), Image = "", BackgroundTransparency = 1 }, s)
	pull()
	ok(table.concat(lineOf(face), " ", 9, 12) == "128 0 128 0.75", "mean of the gradient in a group: " .. table.concat(lineOf(face), " ", 9, 12))
	ok(table.concat(lineOf(face), " ", 33, 37) == "1 2 3 0.5 3", "border")
	ok(lineOf(icon)[8] == "image" and lineOf(icon)[20] == "" and lineOf(icon)[19] == "1", "a picture that is a button")
	hidden(empty)
	face.BackgroundColor3 = Color3.new(0, 0, 0)
	ok(#pull() == 1, "a new color sends one line")
end

function cases.scrolls()
	local s = screen()
	local view = new("ScrollingFrame", { Name = "view", Size = px(200, 100), CanvasSize = UDim2.new(0, 0, 0, 0), AutomaticCanvasSize = Enum.AutomaticSize.Y, ScrollBarThickness = 10 }, s)
	local layout = new("UIListLayout", {}, view)
	local rows = {}
	for i = 1, 5 do rows[i] = new("TextButton", { Name = "row" .. i, Size = UDim2.new(1, 0, 0, 40), Text = "row" }, view) end
	pull()
	seen(rows[3], 0, 80, 200, 20)
	hidden(rows[4])
	ok(view.AbsoluteCanvasSize == Vector2.new(200, 200), "canvas")
	local bar = sent[1000000000 + view[1].born * 4 + 1]
	ok(bar and bar[21] == "190" and bar[22] == "0" and bar[23] == "10" and bar[24] == "50", "scroll bar")
	ok(wheel("Ana", 1000000000 + rows[1][1].born * 4, -1), "the wheel turns")
	pull()
	ok(view.CanvasPosition == Vector2.new(0, 60), "canvas position")
	seen(rows[2], 0, 0, 200, 20)
	at(rows[2], 0, -20, 200, 40)
	hidden(rows[1])
	wheel("Ana", 1000000000 + rows[2][1].born * 4, -9)
	pull()
	at(rows[5], 0, 60, 200, 40)
	bar = sent[1000000000 + view[1].born * 4 + 1]
	ok(bar[22] == "50", "bar at the end")
	ok(not wheel("Ana", 77, 1), "a wheel on nothing")
	view.AutomaticCanvasSize, view.CanvasSize, view.CanvasPosition = Enum.AutomaticSize.None, UDim2.new(0, 0, 3, 0), Vector2.new(0, 0)
	rows[1].Size = UDim2.new(1, 0, 0.5, 0)
	pull()
	at(rows[1], 0, 0, 200, 150)
end

function cases.follows()
	local s = screen()
	local view = new("ScrollingFrame", { Name = "view", Size = px(100, 100), CanvasSize = px(0, 0) }, s)
	local layout = new("UIListLayout", {}, view)
	local calls = 0
	layout:GetPropertyChangedSignal("AbsoluteContentSize"):Connect(function()
		calls += 1
		view.CanvasSize = UDim2.new(0, 0, 0, layout.AbsoluteContentSize.Y)
	end)
	for i = 1, 4 do new("Frame", { Name = "f" .. i, Size = px(50, 50) }, view) end
	pull()
	ok(calls == 1 and view.CanvasSize.Y.Offset == 200, "the script follows its list")
	ok(sent[1000000000 + view[1].born * 4 + 1], "the bar came in the same answer")
	ok(#pull() == 0, "then nothing moves")
end

function cases.folders()
	local s = screen()
	local folder = new("Folder", { Name = "Group" }, s)
	local a = new("Frame", { Name = "a", Size = UDim2.new(0.5, 0, 0, 10) }, folder)
	pull()
	at(a, 0, 0, 640, 10)
	folder.Parent = workspaceItem
	pull()
	hidden(a)
	folder.Parent = s
	pull()
	at(a, 0, 0, 640, 10)
end

-- What keeps an element off the screen, one cause at a time.
function cases.unseen()
	local s = screen()
	local holder = new("Frame", { Name = "TemplateHolder", Size = px(300, 60) }, s)
	local model = new("TextLabel", { Name = "Model", Size = px(200, 40), Text = "[Model]", BackgroundTransparency = 1, TextStrokeTransparency = 0.5 }, holder)
	local function check(what, item, key, value)
		pull()
		ok(lineOf(model) ~= nil, "seen before " .. what)
		local old = item[key]
		item[key] = value
		pull()
		ok(lineOf(model) == nil, "hidden by " .. what)
		item[key] = old
	end
	check("its own Visible", model, "Visible", false)
	check("the Visible of its parent", holder, "Visible", false)
	check("ScreenGui.Enabled", s, "Enabled", false)
	-- The older outline of a text leaves with it.
	check("TextTransparency", model, "TextTransparency", 1)
	check("a place on the left", model, "Position", UDim2.new(0, -200, 0, 0))
	check("a place below", holder, "Position", UDim2.new(0, 0, 1, 0))
	check("an empty text", model, "Text", "")
	check("a parent that is nil", model, "Parent", nil)
	check("ReplicatedStorage", s, "Parent", game:GetService("ReplicatedStorage"))
	holder.ClipsDescendants = true
	check("a parent of size 0 that clips", holder, "Size", px(300, 0))
	check("a place out of a parent that clips", model, "Position", UDim2.new(0, 0, 1, 0))
	-- Only a Folder passes: a model kept in a script waits to be copied.
	for _, class in { "LocalScript", "ModuleScript", "Configuration", "UIListLayout" } do
		local box = Instance.new(class)
		if box:IsA("LocalScript") then box.Disabled = true end
		box.Parent = s
		check("its " .. class, model, "Parent", box)
		check("the " .. class .. " around its parent", holder, "Parent", box)
		if class == "LocalScript" then
			holder.Parent = box
			pull()
			ok(holder.AbsoluteSize == Vector2.new(300, 60), "a script still reads its size")
			holder.Parent = s
		end
		box:Destroy()
	end
	local folder = Instance.new("Folder")
	folder.Parent = s
	holder.Parent = folder
	pull()
	ok(lineOf(model) ~= nil, "seen in a Folder")
	-- The same for a whole screen.
	local pg = players:FindFirstChild("Ana").PlayerGui
	local keeper, other, outer = Instance.new("LocalScript"), Instance.new("Folder"), Instance.new("ScreenGui")
	keeper.Disabled = true
	keeper.Parent, other.Parent, outer.Parent = pg, pg, pg
	check("a screen kept in a script", s, "Parent", keeper)
	s.Parent = other
	pull()
	ok(lineOf(model) ~= nil, "a screen in a Folder")
	s.Parent = outer
	check("the screen around its screen", outer, "Enabled", false)
	s.Parent = pg
	keeper:Destroy() other:Destroy() outer:Destroy()
	pull()
	ok(lineOf(model) ~= nil, "seen again")
	-- A UIStroke has its own transparency.
	new("UIStroke", { Thickness = 2 }, model)
	model.TextTransparency = 1
	pull()
	ok(lineOf(model) ~= nil and lineOf(model)[41] == "0", "a UIStroke stays")
end

function cases.pictures()
	local s = screen()
	local scale = new("UIScale", { Scale = 2 }, s)
	local a = new("ImageLabel", { Name = "a", Size = px(100, 50), Image = "rbxassetid://123", ImageColor3 = Color3.fromRGB(10, 20, 30), ImageTransparency = 0.5, BackgroundTransparency = 1 }, s)
	local function cells(...)
		pull()
		local c, want = lineOf(a), { ... }
		if not c then return fail("the picture is not on screen") end
		ok(#c == 60 and c[8] == "image" and c[20] == "", "cells of a picture")
		local got = table.concat(c, " ", 47)
		ok(got == table.concat(want, " "), "picture: expected " .. table.concat(want, " ") .. ", got " .. got)
	end
	cells("123", 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 200, 100, 0)
	ok(table.concat(lineOf(a), " ", 13, 16) == "10 20 30 0.5", "color of a picture")
	a.ScaleType, a.SliceCenter, a.SliceScale = Enum.ScaleType.Slice, Rect.new(8, 9, 20, 21), 0.5
	cells("123", 1, 0, 0, 0, 0, 8, 9, 20, 21, 1, 200, 100, 0)
	a.ScaleType, a.TileSize, a.ResampleMode = Enum.ScaleType.Tile, UDim2.new(0.5, 0, 0, 10), Enum.ResamplerMode.Pixelated
	cells("123", 2, 0, 0, 0, 0, 8, 9, 20, 21, 1, 100, 20, 1)
	-- One picture of a sheet: only this element is sent again.
	a.ImageRectOffset, a.ImageRectSize, a.ScaleType = Vector2.new(64, 32), Vector2.new(-32, 32), Enum.ScaleType.Fit
	ok(#pull() == 1, "one line for one picture")
	cells("123", 3, 64, 32, -32, 32, 8, 9, 20, 21, 1, 100, 20, 1)
	for file, number in { ["http://www.roblox.com/asset/?id=77"] = "77", ["https://assetdelivery.roblox.com/v1/asset?x=1&ID=78"] = "78", ["rbxassetid:// 79"] = "79", ["80"] = "80",
		["rbxthumb://type=Asset&id=5&w=150&h=150"] = "", ["rbxasset://textures/a.png"] = "", ["https://example.com/?id=5"] = "" } do
		a.Image = file
		pull()
		ok(lineOf(a)[47] == number, "number of " .. file .. ": " .. tostring(lineOf(a)[47]))
	end
	a.ImageTransparency = 1
	pull()
	hidden(a)
	a.ImageTransparency, a.Image = 0, ""
	pull()
	hidden(a)
	scale:Destroy()
	pull()
	local file = players:FindFirstChild("Ana").PlayerGui.File.Logo
	ok(lineOf(file) and lineOf(file)[47] == "4242" and lineOf(file)[48] == "4", "a newer file")
end

-- BillboardGui and SurfaceGui, held by a part of the world.
function cases.boards()
	local pg = players:FindFirstChild("Ana").PlayerGui
	local world = workspaceItem
	-- What the window knows: place, size, elements.
	local places, sizes, faces = {}, {}, {}
	local function look()
		local lines = pull()
		for _, line in lines do
			local c = split(line, "\t")
			local id = tonumber(c[2])
			if c[1] == "board" then ok(#c == (c[4] == "-1" and 26 or 12), "cells of a board: " .. #c) places[id] = c
			elseif c[1] == "unboard" then ok(places[id] ~= nil, "unboard twice") places[id], sizes[id], faces[id] = nil, nil, nil
			elseif c[1] == "bsize" then sizes[id] = c[3] .. " " .. c[4]
			elseif c[1] == "bgui" then
				ok(places[id] and sizes[id], "an element without a board")
				table.remove(c, 2)
				ok(#c == (c[8] == "image" and 60 or 46), "cells of an element of a board: " .. #c)
				faces[id] = faces[id] or {}
				faces[id][tonumber(c[2])] = c
			elseif c[1] == "bgone" then
				ok(faces[id][tonumber(c[3])] ~= nil, "bgone twice")
				faces[id][tonumber(c[3])] = nil
			end
		end
		return lines
	end
	local function idOf(item) return 1000000000 + item[1].born * 4 end
	local function faceIn(board, item) return faces[idOf(board)] and faces[idOf(board)][idOf(item)] end
	local function count(board) local n = 0 for _ in faces[idOf(board)] or {} do n += 1 end return n end

	local post = new("Part", { Name = "Post", Size = Vector3.new(4, 2, 6), Anchored = true, Transparency = 1, CanCollide = false }, world)
	local sign = new("SurfaceGui", { Name = "Sign", CanvasSize = Vector2.new(400, 200), Face = Enum.NormalId.Front, MaxDistance = 90 }, post)
	local words = new("TextLabel", { Name = "Words", Size = UDim2.new(1, 0, 0.5, 0), Text = "Eggs" }, sign)
	local button = new("TextButton", { Name = "Buy", Size = UDim2.new(0.5, 0, 0.5, 0), Position = UDim2.new(0, 0, 0.5, 0), Text = "Buy" }, sign)
	look()
	local c = places[idOf(sign)]
	ok(c and table.concat(c, " ", 4) == "5 0 0 1 90 1 400 200 0" and tonumber(c[3]) == number(post), "place of a SurfaceGui: " .. table.concat(c or {}, " "))
	ok(win(post[1]).holding, "an invisible part is told")
	ok(count(sign) == 0, "nobody looks: no content")
	__gui_canvas(idOf(sign), 400, 200)
	look()
	ok(sizes[idOf(sign)] == "400 200" and count(sign) == 2, "content of a SurfaceGui")
	c = faceIn(sign, button)
	ok(c and table.concat(c, " ", 21, 24) == "0 100 200 100" and c[19] == "1", "a button at its place")
	ok(#look() == 0, "nothing changed")
	words.Text = "Rare eggs"
	ok(#look() == 1 and faceIn(sign, words)[20] == "Rare eggs", "one line for one text")
	words.Visible = false
	look()
	ok(count(sign) == 1, "a hidden element leaves")
	words.Visible = true
	__gui_canvas(idOf(sign), 400, 200)
	ok(#look() == 1 and count(sign) == 2, "and comes back")
	-- A click, from the player who watches.
	local clicks = 0
	button.MouseButton1Click:Connect(function() clicks += 1 end)
	ok(__gui_click("Ana", idOf(button)), "a click on a button of the world")
	ok(clicks == 1, "the script hears it")
	-- A list of the world, seen through: the wheel finds it all the same.
	local view = new("ScrollingFrame", { Name = "List", Size = UDim2.new(0.5, 0, 0.5, 0), Position = UDim2.new(0.5, 0, 0.5, 0), CanvasSize = UDim2.new(0, 0, 0, 300), BackgroundTransparency = 1, BorderSizePixel = 0 }, sign)
	look()
	ok(faceIn(sign, view) and faceIn(sign, view)[19] == "2", "a list is told")
	ok(wheel("Ana", idOf(view), -1) and view.CanvasPosition == Vector2.new(0, 60), "the wheel turns a list of the world")
	__gui_canvas(idOf(sign), 0, 0)
	look()
	ok(not wheel("Ana", idOf(view), -1), "not one that nobody sees")
	view:Destroy()
	-- Not looked at any more.
	words.Text = "Nobody reads"
	ok(#look() == 0, "a board that nobody sees costs nothing")
	ok(not __gui_click("Ana", idOf(button)), "and hears nothing")
	faces[idOf(sign)] = nil
	__gui_canvas(idOf(sign), 200, 100)
	look()
	ok(count(sign) == 2 and faceIn(sign, words)[20] == "Nobody reads" and table.concat(faceIn(sign, button), " ", 21, 24) == "0 50 100 50", "seen again, at another size")
	-- A new program of the window knows nothing: the same size is said again.
	__gui_canvas(idOf(sign), 0, 0)
	look()
	faces[idOf(sign)], sizes[idOf(sign)] = nil, nil
	__gui_canvas(idOf(sign), 200, 100)
	look()
	ok(sizes[idOf(sign)] == "200 100" and count(sign) == 2, "told again at the same size")
	-- What hides a board.
	local function hides(what, item, key, value)
		local old = item[key]
		item[key] = value
		look()
		ok(places[idOf(sign)] == nil and count(sign) == 0, "hidden by " .. what)
		item[key] = old
		look()
		ok(places[idOf(sign)] ~= nil and count(sign) == 0, "shown again after " .. what)
	end
	hides("Enabled", sign, "Enabled", false)
	hides("ReplicatedStorage", post, "Parent", game:GetService("ReplicatedStorage"))
	hides("no part", sign, "Parent", world)
	-- A copy has its own board, on the copied part.
	local twin = post:Clone()
	twin.Parent = world
	look()
	local other = twin.Sign
	ok(places[idOf(other)] and tonumber(places[idOf(other)][3]) == number(twin), "a copied board")
	__gui_canvas(idOf(other), 400, 200)
	other.Words.Text = "Copy"
	look()
	ok(faceIn(other, other.Words)[20] == "Copy" and count(sign) == 0, "with its own content")
	-- In PlayerGui, with an Adornee that is a copy.
	local tag = new("BillboardGui", { Name = "Tag", Size = UDim2.new(4, 10, 1, 0), StudsOffset = Vector3.new(0, 3, 0), AlwaysOnTop = true, SizeOffset = Vector2.new(0, 0.5), Active = false }, pg)
	local name = new("TextLabel", { Name = "Pet", Size = UDim2.new(1, 0, 1, 0), TextScaled = true, Text = "Cat" }, tag)
	look()
	ok(places[idOf(tag)] == nil, "a board without a part")
	tag.Adornee = twin
	look()
	c = places[idOf(tag)]
	ok(c and table.concat(c, " ", 4) == "-1 1 0 1 0 0 4 10 1 0 0 0 0 0 3 0 0 0 0 0 0.5 0 -1" and tonumber(c[3]) == number(twin), "place of a BillboardGui: " .. table.concat(c or {}, " "))
	__gui_canvas(idOf(tag), 120, 30)
	look()
	local small = tonumber(faceIn(tag, name)[17])
	__gui_canvas(idOf(tag), 240, 60)
	look()
	ok(small > 20 and tonumber(faceIn(tag, name)[17]) > small * 1.8 and sizes[idOf(tag)] == "240 60", "the text follows the size")
	-- On an attachment, then on a model.
	local spot = new("Attachment", { Name = "Spot", CFrame = CFrame.new(1, 2, 3) }, twin)
	tag.Adornee = spot
	look()
	ok(table.concat(places[idOf(tag)], " ", 14, 16) == "1 2 3", "above an attachment")
	spot.CFrame = CFrame.new(4, 5, 6)
	look()
	ok(table.concat(places[idOf(tag)], " ", 14, 16) == "4 5 6", "that moves")
	local pet = new("Model", { Name = "Pet" }, world)
	twin.Parent = pet
	tag.Adornee = pet
	look()
	ok(places[idOf(tag)] and tonumber(places[idOf(tag)][3]) == number(twin), "above a model")
	tag.PlayerToHideFrom = players:FindFirstChild("Ana")
	look()
	ok(places[idOf(tag)] == nil, "PlayerToHideFrom")
	tag.PlayerToHideFrom = nil
	look()
	pet:Destroy()
	look()
	ok(places[idOf(tag)] == nil and places[idOf(other)] == nil and places[idOf(sign)] ~= nil, "a part destroyed")
	tag:Destroy()
	post:Destroy()
	look()
	ok(next(places) == nil, "no board left")
end

function cases.clicks()
	local s = screen()
	local events = {}
	local button = new("TextButton", { Name = "Buy", Size = px(100, 40), Position = px(10, 100) }, s)
	for _, key in { "MouseButton1Down", "MouseButton1Up", "MouseButton1Click", "Activated" } do
		button[key]:Connect(function(x) table.insert(events, key .. (rawType(x) == "number" and x or "")) end)
	end
	local field = new("TextBox", { Name = "field", Size = px(80, 20) }, s)
	pull()
	local id = 1000000000 + button[1].born * 4
	ok(__gui_click("Ana", id), "clicked")
	ok(table.concat(events, " ") == "MouseButton1Down60 MouseButton1Up60 MouseButton1Click Activated", "events: " .. table.concat(events, " "))
	ok(not __gui_click("Nobody", id) and not __gui_click("Ana", 12), "wrong player or number")
	button.Interactable = false
	ok(not __gui_click("Ana", id) and #events == 4, "not interactable")
	pull()
	ok(lineOf(button)[19] == "0", "the window knows")
	button.Interactable, button.Visible = true, false
	ok(not __gui_click("Ana", id), "hidden since the last answer")
	button.Visible = true
	button.Activated:Connect(function() button:Destroy() end)
	pull()
	ok(__gui_click("Ana", id) and not __gui_click("Ana", id), "destroyed by its click")
	pull()
	hidden(button)
	ok(__gui_click("Ana", 1000000000 + field[1].born * 4) and field:IsFocused(), "focus")
end

function cases.pointer()
	local s = screen()
	local said = {}
	local box = new("Frame", { Name = "box", Size = px(200, 100), Position = px(10, 100), ClipsDescendants = true }, s)
	local button = new("TextButton", { Name = "button", Size = px(300, 40), Position = px(20, 0) }, box)
	for _, item in { box, button } do
		for _, key in { "MouseEnter", "MouseLeave" } do
			item[key]:Connect(function(x, y) table.insert(said, item.Name .. string.sub(key, 6) .. x .. "," .. y) end)
		end
	end
	local function heard(text, why)
		ok(table.concat(said, " ") == text, why .. ": " .. table.concat(said, " "))
		table.clear(said)
	end
	pull()
	__gui_over(20, 120)
	heard("boxEnter20,62", "beside the button")
	__gui_over(40, 120)
	heard("buttonEnter40,62", "the button, still in the box")
	__gui_over(41, 120)
	heard("", "nothing new")
	__gui_over(250, 120)
	heard("boxLeave250,62 buttonLeave250,62", "what is cut is not there")
	__gui_over(40, 160)
	heard("boxEnter40,102", "under the button")
	button.Position = px(20, 40)
	pull()
	__gui_still()
	heard("buttonEnter40,102", "the button comes under the pointer")
	button.Visible = false
	pull()
	__gui_still()
	heard("buttonLeave40,102", "and is hidden")
	__gui_over()
	heard("boxLeave0,0", "out of the window")
end

function cases.sizes()
	local s = screen()
	local a = new("Frame", { Name = "a", Size = UDim2.new(1, 0, 1, 0) }, s)
	pull()
	at(a, 0, 0, 1280, 720)
	resize(700, 400)
	pull()
	at(a, 0, 0, 700, 400)
	ok(workspaceItem.CurrentCamera.ViewportSize == Vector2.new(700, 400) and s.AbsoluteSize == Vector2.new(700, 400), "sizes that scripts read")
	resize(1280, 720)
	pull()
	at(a, 0, 0, 1280, 720)
end

function cases.file()
	screen()
	pull()
	local list = players:FindFirstChild("Ana").PlayerGui.File.List
	at(list, 0, 58, 200, 100)
	at(list.B, 0, 118, 200, 90)
	seen(list.B, 0, 118, 200, 40)
	ok(lineOf(list.A)[20] == "Première\\nligne", "text of the file")
	ok(list.AbsoluteCanvasSize.Y == 150, "canvas of the file")
end

-- The cases are a script of Ana, on her own computer. What the window does to
-- the play does not come from there.
local plainClick, plainWheel = __gui_click, __wheel
__gui_click = function(...) return as(nil, plainClick, ...) end
__wheel = function(...) return as(nil, plainWheel, ...) end
__gui()
later(1.2, function() run({ path = "cases", who = clients[1], dead = false }, function()
	local names = {}
	for name in cases do table.insert(names, name) end
	table.sort(names)
	pull()
	for _, name in names do
		rawPrint("case " .. name)
		local good, reason = rawXpcall(cases[name], explain)
		if not good then fail(name .. ": " .. rawTostring(reason)) end
		ok(#pull() == 0, name .. ": something still moves")
	end
	rawPrint("checks " .. checksDone .. " failed " .. problems)
end) end)
end)()
