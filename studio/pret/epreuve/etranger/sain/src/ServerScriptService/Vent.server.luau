local tree = workspace.Arbre
while task.wait(1) do
	for _, thing in tree:GetDescendants() do
		if thing:IsA("BasePart") then
			thing.Orientation += Vector3.new(0, 1, 0)
		end
	end
end
