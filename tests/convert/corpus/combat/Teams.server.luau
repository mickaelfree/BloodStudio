local teams = { rouge = {}, bleu = {} }
local order = { "rouge", "bleu" }

local function smallest()
	local best, count = nil, math.huge
	for _, name in order do
		if #teams[name] < count then best, count = name, #teams[name] end
	end
	return best
end

for _, name in { "Ana", "Bob", "Chloé", "Dany", "Eve" } do
	local team = smallest()
	table.insert(teams[team], name)
end
print(teams)
local a, b = teams.rouge, teams.bleu
teams.rouge, teams.bleu = b, a
print(#teams.rouge < #teams.bleu, teams.rouge[1] .. " contre " .. teams.bleu[1])
