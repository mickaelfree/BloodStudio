-- SPDX-License-Identifier: GPL-3.0-only
-- Lines `STEP microseconds limit`: keep the best of five runs of each step.
local stdio = require("@lune/stdio")
local process = require("@lune/process")
local best: { [string]: number }, limits: { [string]: number }, order = {}, {}, {}
for line in string.gmatch(stdio.readToEnd(), "[^\n]+") do
	local name, time, limit = string.match(line, "^(%S+) (%d+) (%d+)$")
	if not name then
		if string.find(line, "is not written yet", 1, true) then print("vitesse : pas encore écrit") process.exit(0) end
		print(line)
		process.exit(1)
	end
	if not best[name :: string] then table.insert(order, name) end
	best[name :: string] = math.min(best[name :: string] or math.huge, tonumber(time) :: number)
	limits[name :: string] = tonumber(limit) :: number
end
local code = 0
for _, name in order do
	local slow = best[name] > limits[name] * 1000
	if slow then code = 1 end
	print(string.format("%8.1f ms %s%s", best[name] / 1000, name, if slow then ` : plus de {limits[name]} ms, DÉFAUT` else ""))
end
process.exit(code)
