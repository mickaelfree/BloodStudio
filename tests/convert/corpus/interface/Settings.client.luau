-- Réglages avec valeurs par défaut par métatable
local defaults = { music = 0.5, sfx = 1, ["low graphics"] = false, language = "fr" }
local settings_ = setmetatable({}, { __index = defaults, __newindex = function(t, k, v)
	assert(defaults[k] ~= nil, `réglage inconnu : {k}`)
	assert(type(v) == type(defaults[k]), "mauvais type")
	rawset(t, k, v)
end })
settings_.music = 0
print(pcall(function() settings_.musique = 1 end))
print(pcall(function() settings_.sfx = "fort" end))
settings_["low graphics"] = true
print(settings_.music, settings_.sfx, settings_["low graphics"], settings_.language)
local frame = script.Parent:WaitForChild("Panel")
frame.Close.MouseButton1Click:Connect(function() frame.Visible = not frame.Visible end)
frame.Visible = true
