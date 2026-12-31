-- SPDX-License-Identifier: GPL-3.0-only
-- Luau files that must be refused, at the line their first comment gives.
local process = require("@lune/process")
local records = require("./records")

local good, bad = 0, 0
for _, r in records.read(process.args[1]) do
	local said = r.fields.read_luau or r.fields.write_blood
	local line = string.match(r.fields.source or "", "^%-%- attendu : (%d+)")
	if said and string.find(said, "is not written yet", 1, true) then print("missing " .. string.match(said, "(%S+) is not written yet") :: string)
	elseif r.whole and said and string.match(said, "^%d+") == line then good += 1
	else
		bad += 1
		print(`BAD 1 {r.name} doit être refusé à la ligne {line}\n  {if r.whole then said or "accepté" else "PLANTE"}`)
	end
end
print(`count {good} files refused as expected`)
process.exit(if bad == 0 then 0 else 1)
