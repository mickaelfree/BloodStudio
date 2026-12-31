local recipes = {
	{ out = "planche", n = 4, needs = { bois = 1 } },
	{ out = "baton", n = 4, needs = { planche = 2 } },
	{ out = "epee", n = 1, needs = { baton = 1, planche = 2 }, station = "etabli" },
}

local function canCraft(bag, recipe, station)
	if recipe.station and recipe.station ~= station then
		return false, "il faut : " .. recipe.station
	end
	for id, n in pairs(recipe.needs) do
		if (bag[id] or 0) < n then return false, ("manque %s"):format(id) end
	end
	return true
end

local function craft(bag, index, station)
	local recipe = recipes[index]
	local ok, why = canCraft(bag, recipe, station)
	if not ok then return nil, why end
	for id, n in recipe.needs do bag[id] -= n end
	bag[recipe.out] = (bag[recipe.out] or 0) + recipe.n
	return recipe.out
end

local bag = { bois = 3 }
print(craft(bag, 2))
print(craft(bag, 1), craft(bag, 1))
print(craft(bag, 2))
print(craft(bag, 3))
print(craft(bag, 3, "etabli"), bag)
