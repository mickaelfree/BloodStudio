local Upgrades = require(script.Parent.Upgrades)
for _, id in { "vitesse", "saut", "chance" } do
	print(id, Upgrades.cost(id, 1), Upgrades.cost(id, 10), Upgrades.afford(id, 1, 5000))
	print(string.format("%.3f", Upgrades.list[id].effect(3)))
end
print(pcall(Upgrades.cost, "vol", 1))
print(pcall(function() (Upgrades :: any).x = 1 end))
