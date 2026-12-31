-- Plus court chemin sur une grille (parcours en largeur).
local Pathing = {}
local DIRS = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }

local function key(x, y) return x .. "," .. y end

function Pathing.parse(text: string)
	local grid, start, goal = {}, nil, nil
	for y, line in text:split("\n") do
		grid[y] = {}
		for x = 1, #line do
			local c = line:sub(x, x)
			grid[y][x] = c ~= "#"
			if c == "S" then start = { x, y } elseif c == "G" then goal = { x, y } end
		end
	end
	return grid, start, goal
end

function Pathing.find(grid, from, to): ({ { number } }?, number)
	local queue, head = { from }, 1
	local came = { [key(from[1], from[2])] = from }
	while head <= #queue do
		local at = queue[head]
		head += 1
		if at[1] == to[1] and at[2] == to[2] then
			local path = {}
			while at ~= from do
				table.insert(path, 1, at)
				at = came[key(at[1], at[2])]
			end
			return path, head
		end
		for _, d in DIRS do
			local x, y = at[1] + d[1], at[2] + d[2]
			local row = grid[y]
			if not row or not row[x] or came[key(x, y)] then continue end
			came[key(x, y)] = at
			queue[#queue + 1] = { x, y }
		end
	end
	return nil, head
end

return Pathing
