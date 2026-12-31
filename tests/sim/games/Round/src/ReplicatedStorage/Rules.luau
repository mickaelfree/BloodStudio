local Rules = { times = require(script.Times), loads = 0 }
Rules.__index = Rules
function Rules.new(name)
	return setmetatable({ name = name }, Rules)
end
function Rules:describe()
	return self.name .. " lasts " .. self.times.round
end
print("rules loaded")
return Rules
