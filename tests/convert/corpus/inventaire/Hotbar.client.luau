local UserInputService = game:GetService("UserInputService")
local ContextActionService = game:GetService("ContextActionService")
local slots, selected = { "epee", nil, "potion" }, 1
local keys = { One = 1, Two = 2, Three = 3 }

local function select_(index: number)
	if index == selected then selected = 0 else selected = index end
	print("case", selected, slots[selected] or "vide")
end

UserInputService.InputBegan:Connect(function(input, processed)
	if processed then return end
	local index = keys[input.KeyCode.Name]
	if index then
		select_(index)
	elseif input.KeyCode == Enum.KeyCode.Q then
		slots[selected] = nil
	elseif input.KeyCode == Enum.KeyCode.E or input.KeyCode == Enum.KeyCode.ButtonX then
		select_(3)
	end
end)

ContextActionService:BindAction("Lacher", function(_name, state)
	return Enum.ContextActionResult.Pass, state
end, false, Enum.KeyCode.G)
