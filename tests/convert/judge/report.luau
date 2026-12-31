-- SPDX-License-Identifier: GPL-3.0-only
-- Join the logs of all parts: totals, defects with their smallest example, and
-- what is not written yet. Usage: report FOLDER
local fs = require("@lune/fs")
local process = require("@lune/process")

local folder = process.args[1]
local counts: { [string]: number }, missing: { [string]: boolean } = {}, {}
local defects: { [string]: { times: number, text: string } } = {}
local names = {}
for _, name in fs.readDir(folder) do if string.find(name, "%.log$") then table.insert(names, name) end end
table.sort(names)
for _, name in names do
	local reason, text = nil :: string?, {}
	local finished = false
	local function close()
		if not reason then return end
		local times, what = string.match(reason, "^BAD (%d+) (.*)$")
		local d = defects[what :: string] or { times = 0, text = "" }
		defects[what :: string] = d
		d.times += tonumber(times) :: number
		local body = table.concat(text, "\n")
		if d.text == "" or #body < #d.text then d.text = body end
		reason = nil
	end
	for line in string.gmatch(fs.readFile(`{folder}/{name}`), "([^\n]*)\n?") do
		if string.sub(line, 1, 2) == "  " and reason then table.insert(text, line); continue end
		close()
		local n, what = string.match(line, "^count (%d+) (.*)$")
		if n then counts[what :: string] = (counts[what :: string] or 0) + tonumber(n) :: number; finished = true
		elseif string.find(line, "^missing ") then missing[string.sub(line, 9)] = true
		elseif string.find(line, "^BAD ") then reason, text = line, {}
		elseif string.find(line, "^note ") then print(line)
		elseif string.find(line, "^file ") then finished = true
		elseif line ~= "" then defects[`{name} : {line}`] = { times = 1, text = "" } end
	end
	close()
	if not finished then defects[`{name} : le juge s'est arrêté`] = { times = 1, text = "" } end
end
local function sorted(map: { [string]: any }): { string }
	local keys = {}
	for key in map do table.insert(keys, key) end
	table.sort(keys)
	return keys
end
for _, key in sorted(counts) do print(string.format("%8d %s", counts[key], key)) end
for _, key in sorted(missing) do print(`pas encore écrit : {key}`) end
local list = sorted(defects)
table.sort(list, function(a, b) return if defects[a].times == defects[b].times then a < b else defects[a].times > defects[b].times end)
for _, key in list do print(`DÉFAUT x{defects[key].times} {key}\n{defects[key].text}`) end
print(if #list == 0 then "aucun défaut" else `{#list} sortes de défauts`)
process.exit(if #list == 0 then 0 else 1)
