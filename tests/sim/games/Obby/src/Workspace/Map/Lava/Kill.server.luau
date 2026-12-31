local part = script.Parent
debounce = false

function onTouched(hit)
	local humanoid = hit.Parent:FindFirstChildOfClass("Humanoid")
	if humanoid and not debounce then
		debounce = true
		humanoid.Health = 0
		wait(1)
		debounce = false
	end
end

part.Touched:connect(onTouched)
