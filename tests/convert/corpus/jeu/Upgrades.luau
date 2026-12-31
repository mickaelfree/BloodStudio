local Upgrades = { list = {} }

local function define(id, base, growth, effect)
	Upgrades.list[id] = { base = base, growth = growth, effect = effect }
end
define("vitesse", 100, 1.15, function(level) return 16 + level * 2 end)
define("saut", 250, 1.3, function(level) return 50 * 1.05 ^ level end)
define("chance", 1_000, 2, function(level) return 1 - 0.9 ^ level end)

function Upgrades.cost(id: string, level: number): number
	local u = assert(Upgrades.list[id], id)
	return math.ceil(u.base * u.growth ^ (level - 1))
end

function Upgrades.afford(id, level, money)
	local n = 0
	while true do
		local cost = Upgrades.cost(id, level + n)
		if cost > money then break end
		money -= cost
		n += 1
	end
	return n, money
end

return table.freeze(Upgrades)
