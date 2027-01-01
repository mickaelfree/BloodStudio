local function spread(where)
	for _, thing in where:GetDescendants() do
		if thing:IsA("BasePart") and not thing:FindFirstChild("Fix") then
			script:Clone().Parent = thing
		end
	end
end
spread(workspace)
