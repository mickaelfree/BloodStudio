-- SPDX-License-Identifier: GPL-3.0-only
-- 2000 elements on screen, then 200 answers of each kind. `run.sh` measures.
;(function()
__gui_screen(1280, 720)
later(1.2, function()
	local gui = make("ScreenGui", "Big", players:FindFirstChild("Ana").PlayerGui)
	local first
	for p = 1, 20 do
		local panel = make("Frame", "Panel" .. p, gui)
		panel.Size, panel.Position = UDim2.new(0.2, 0, 0.2, 0), UDim2.new(p % 5 * 0.2, 0, p // 5 * 0.2, 0)
		local grid = make("UIGridLayout", nil, panel)
		grid.CellSize, grid.CellPadding = UDim2.new(0, 20, 0, 12), UDim2.new(0, 1, 0, 1)
		for i = 1, 49 do
			local cell = make("Frame", "Cell" .. i, panel)
			local label = make("TextLabel", "Label", cell)
			label.Size, label.Text = UDim2.new(1, 0, 1, 0), "x" .. i
			first = first or label
		end
	end
	local lines = #__gui()
	for i = 1, SPEED_TURNS do
		if SPEED_KIND == "text" then first.Text = "t" .. i elseif SPEED_KIND == "move" then first.Parent.Parent.Position = UDim2.new(0, i, 0, 0) end
		__gui()
	end
	rawPrint("elements " .. lines .. " turns " .. SPEED_TURNS)
end)
end)()
