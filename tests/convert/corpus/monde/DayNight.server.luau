local Lighting = game:GetService("Lighting")
local HOURS_PER_SECOND = 24 / 20
Lighting.ClockTime = 14
local phases = {
	{ from = 6, name = "jour", ambient = Color3.fromRGB(130, 130, 130) },
	{ from = 18, name = "soir", ambient = Color3.new(.4, .3, .3) },
	{ from = 21, name = "nuit", ambient = Color3.fromHex("#101030") },
}
local current
task.spawn(function()
	for _ = 1, 15 do
		local dt = task.wait(1)
		Lighting.ClockTime = (Lighting.ClockTime + dt * HOURS_PER_SECOND) % 24
		local phase = phases[#phases]
		for _, p in phases do if Lighting.ClockTime >= p.from then phase = p end end
		if phase ~= current then
			current = phase
			Lighting.Ambient = phase.ambient
			print(`{phase.name} à {math.round(Lighting.ClockTime * 10) / 10} h`)
		end
	end
end)
