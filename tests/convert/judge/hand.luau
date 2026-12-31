-- SPDX-License-Identifier: GPL-3.0-only
-- Exact Blood written by hand, beside the Luau it means (`X.luau`), or beside the
-- line and a word of the refusal (`X.txt`). Usage: hand RECORDS
local fs = require("@lune/fs")
local process = require("@lune/process")
local bytecode = require("./bytecode")
local records = require("./records")
local tokens = require("./tokens")

local good, bad = 0, 0
local function wrong(name: string, why: string)
	bad += 1
	print(`BAD 1 {name}\n  {why}`)
end
for _, r in records.read(process.args[1]) do
	local f, base = r.fields, string.gsub(r.name, "%.blood$", "")
	local said = f.read_blood or f.write_luau or f.proof
	if not r.whole then wrong(r.name, "PLANTE") continue end
	if said and string.find(said, "is not written yet", 1, true) then
		print("missing " .. string.match(said, "(%S+) is not written yet") :: string)
		continue
	end
	if fs.isFile(base .. ".txt") then
		local line, word = string.match(fs.readFile(base .. ".txt"), "^(%d+) (%S+)")
		if not said then wrong(r.name, "aurait dû être refusé")
		elseif string.match(said, "^%d+") ~= line then wrong(r.name, `ligne {line} attendue : {said}`)
		elseif not string.find(said, word :: string, 1, true) then wrong(r.name, `la raison ne dit pas « {word} » : {said}`)
		else good += 1 end
		continue
	end
	if said or not f.back then wrong(r.name, said or "rien") continue end
	local want = fs.readFile(base .. ".luau")
	local expected, reason = bytecode.of(want)
	assert(expected, `{base}.luau : {reason}`)
	local got, why = bytecode.of(f.back)
	local words = tokens.differ((tokens.of(want)), if got then (tokens.of(f.back)) else {})
	if not got then wrong(r.name, why :: string)
	elseif got ~= expected or words ~= "" then wrong(r.name, if words ~= "" then words else "bytecode différent")
	else good += 1 end
end
print(`count {good} Blood files by hand`)
process.exit(if bad == 0 then 0 else 1)
