local Players, CollectionService = game:GetService("Players"), game:GetService("CollectionService")
local VALUES = { Or = 10, Argent = 5; Bronze = 1 }

local folder = Instance.new("Folder", workspace)
for i, kind in { "Or", "Argent", "Bronze", "Or" } do
	local coin = Instance.new("Part")
	coin.Name = kind
	coin.Shape = Enum.PartType.Cylinder
	coin.Color = kind == "Or" and Color3.new(1, .84, 0) or Color3.new(.7, .7, .7)
	coin.Position = Vector3.new(i * 5, 3, 0)
	local taken = false
	coin.Touched:Connect(function(hit)
		local player = Players:GetPlayers()[1]
		if taken or not player then return end
		taken = true
		player:SetAttribute("Coins", (player:GetAttribute("Coins") or 0) + VALUES[kind])
		coin:Destroy()
	end)
	coin.Parent = folder
end
