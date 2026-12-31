local quests = {
	{ id = "bois", goal = 3, reward = function(p) return `+{10 * p}` end },
	{ id = "slime", goal = 2, reward = function(p) return "épée" .. ("!"):rep(p) end, after = "bois" },
}
local progress: { [string]: number }, finished: { [string]: true } = {}, {}

local function available(q) return not finished[q.id] and (q.after == nil or finished[q.after] == true) end

local function event(kind: string, n: number?)
	for level, q in quests do
		if q.id ~= kind or not available(q) then continue end
		progress[kind] = math.min((progress[kind] or 0) + (n or 1), q.goal)
		print(kind, progress[kind] .. "/" .. q.goal)
		if progress[kind] == q.goal then
			finished[kind] = true
			print("fini", q.reward(level))
		end
	end
end

event("slime") event("bois") event("bois", 5) event("bois"); event("slime", 2)
print(next(finished) ~= nil, progress)
