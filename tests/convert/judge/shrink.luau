-- SPDX-License-Identifier: GPL-3.0-only
-- Make a failing program as small as possible. Run it from tests/convert:
--   lune run judge/shrink "part of the defect" FILE.luau
--   lune run judge/shrink "part of the defect" programs 345
local fs = require("@lune/fs")
local process = require("@lune/process")
local records = require("./records")

local BENCH = "../../build/convbench"
local wanted, first, second = process.args[1], process.args[2], process.args[3]
local work = `../../build/shrink-{second or "file"}-{#wanted}`
local source
if second then
	fs.writeFile(work .. ".rec", process.exec(BENCH, { first, second, tostring(tonumber(second) :: number + 1) }).stdout)
	source = records.read(work .. ".rec")[1].fields.source
else source = fs.readFile(first) end

local function fails(text: string): boolean
	fs.writeFile(work .. ".luau", text)
	fs.writeFile(work .. ".rec", process.exec(BENCH, { "files", work .. ".luau" }).stdout)
	local said = process.exec("lune", { "run", "judge/judge", work .. ".rec" }).stdout
	return string.find(said, wanted, 1, true) ~= nil and string.find(said, "Luau ne lit pas la source", 1, true) == nil
end
assert(fails(source), "this program does not show that defect")

local parts: { string } = {}
local at = 1
while at <= #source do
	local stop = select(2, string.find(source, "^[%w_\128-\255]+", at)) or select(2, string.find(source, "^%s+", at)) or at
	table.insert(parts, string.sub(source, at, stop :: number))
	at = stop :: number + 1
end
local size = #parts // 2
while size >= 1 do
	local i, changed = 1, false
	while i <= #parts do
		local less = table.clone(parts)
		for _ = 1, math.min(size, #less - i + 1) do table.remove(less, i) end
		if #less > 0 and fails(table.concat(less)) then parts, changed = less, true else i += size end
	end
	if not changed or size > 1 then size //= 2 end
end
print(table.concat(parts))
fs.removeFile(work .. ".luau")
fs.removeFile(work .. ".rec")
