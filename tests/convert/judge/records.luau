-- SPDX-License-Identifier: GPL-3.0-only
-- The records that convbench writes, see tests/convert/bench/bench.blood.
local fs = require("@lune/fs")

local records = {}
export type Record = { name: string, fields: { [string]: string }, whole: boolean }

function records.read(path: string): { Record }
	local text = fs.readFile(path)
	local out, at = {}, 1
	while at <= #text do
		local stop = string.find(text, "\n", at, true) or #text + 1
		local line = string.sub(text, at, stop - 1)
		at = stop + 1
		local name = string.match(line, "^TRY (.*)$")
		local key, size = string.match(line, "^F (%S+) (%d+)$")
		if name then table.insert(out, { name = name, fields = {}, whole = false })
		elseif key then
			out[#out].fields[key] = string.sub(text, at, at + (tonumber(size) :: number) - 1)
			at += (tonumber(size) :: number) + 1
		elseif line == "END" then out[#out].whole = true end
	end
	return out
end

return records
