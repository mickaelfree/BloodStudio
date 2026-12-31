-- Tirage pondéré, avec une graine fixe pour pouvoir le refaire.
local rng = Random.new(1234)
local TABLE = {
	{ "commun", 70 },
	{ "rare", 25 },
	{ "légendaire", 5 },
}

local function total(list) local sum = 0 for _, e in list do sum += e[2] end return sum end

local function roll()
	local x = rng:NextNumber() * total(TABLE)
	for _, entry in TABLE do
		x -= entry[2]
		if x <= 0 then return entry[1] end
	end
	return TABLE[#TABLE][1]
end

local seen = {}
for _ = 1, 500 do
	local r = roll()
	seen[r] = (seen[r] or 0) + 1
end
print(seen)
print(rng:NextInteger(1, 6), rng:NextInteger(1, 6))
