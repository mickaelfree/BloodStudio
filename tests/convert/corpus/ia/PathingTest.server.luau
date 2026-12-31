local Pathing = require(script.Parent.Pathing)
local MAP = [[
S.#...
..#.#.
....#G]]
local grid, s, g = Pathing.parse(MAP)
local path, visited = Pathing.find(grid, s, g)
print(#path, visited, path[#path])
grid[2][6] = false
print(Pathing.find(grid, s, g))
