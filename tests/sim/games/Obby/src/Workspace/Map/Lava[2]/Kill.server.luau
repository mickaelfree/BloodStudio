-- Same global names as the other lava, on purpose: they must not mix.
debounce = false
function onTouched(hit)
	local humanoid = hit.Parent:FindFirstChild("Humanoid")
	if humanoid and not debounce then
		debounce = true
		humanoid:TakeDamage(40)
		debounce = false
	end
end
script.Parent.Touched:Connect(onTouched)
