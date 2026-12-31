--!optimize 2
-- Collines simples, sans bruit de Perlin.
local SIZE, STEP = 5, 4
local function height(x: number, z: number): number
	return math.floor((math.sin(x / 7) + math.cos(z / 5)) * 3 + 0.5)
end
local heights = table.create(SIZE * SIZE, 0)
for x = 0, SIZE - 1 do
	for z = 0, SIZE - 1 do
		heights[x * SIZE + z + 1] = height(x * STEP, z * STEP)
	end
end
local highest, at = -math.huge, 0
for i, h in heights do
	if h > highest then highest, at = h, i end
end
print(highest, (at - 1) // SIZE, (at - 1) % SIZE)
print(table.concat(heights, " "))
