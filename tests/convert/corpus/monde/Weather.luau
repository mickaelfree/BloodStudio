local Weather = { current = "soleil", listeners = {} }
local NEXT = {
	soleil = { "nuages", "soleil" },
	nuages = { "pluie", "soleil" },
	pluie = { "orage ⚡", "nuages" },
	["orage ⚡"] = { "pluie" },
}

function Weather.onChange(callback)
	local id = #Weather.listeners + 1
	Weather.listeners[id] = callback
	return function() Weather.listeners[id] = nil end
end

function Weather.step(pick)
	local choices = NEXT[Weather.current]
	local old = Weather.current
	Weather.current = choices[(pick - 1) % #choices + 1]
	if old == Weather.current then return false end
	for _, f in pairs(Weather.listeners) do f(Weather.current, old) end
	return true
end

return Weather
