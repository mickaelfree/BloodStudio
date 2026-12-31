-- SPDX-License-Identifier: GPL-3.0-only
-- Read what convbench wrote and decide. Usage: judge FILE… [--sources FILE…]
-- One line `ok …`, `missing STAGE` or `BAD reason` per finding, then `count …`.
local fs = require("@lune/fs")
local process = require("@lune/process")
local bytecode = require("./bytecode")
local records = require("./records")
local tokens = require("./tokens")
local world = require("./world")

type Record = records.Record

local counts: { [string]: number } = {}
local function count(what: string) counts[what] = (counts[what] or 0) + 1 end
local missing: { [string]: boolean } = {}
-- reason -> the shortest program that shows it
local worst: { [string]: { times: number, name: string, detail: string, source: string } } = {}
local function bad(r: Record, reason: string, detail: string, source: string?)
	local text = source or r.fields.source or ""
	local w = worst[reason]
	if not w then w = { times = 0, name = r.name, detail = detail, source = text }; worst[reason] = w end
	w.times += 1
	if #text < #w.source then w.name, w.detail, w.source = r.name, detail, text end
end
local function kind_of(message: string): string
	message = string.gsub(message, "^%d+ ", "")
	message = string.gsub(message, "`[^`]*`", "`…`")
	message = string.gsub(message, "'[^']*'", "'…'")
	message = string.gsub(message, "\"[^\"]*\"", "\"…\"")
	return string.sub((string.gsub(message, "%d+", "N")), 1, 90)
end

-- Written later by another part of the swarm.
local function absent(r: Record, stage: string): boolean
	local said = r.fields[stage]
	if said and string.find(said, "is not written yet", 1, true) then
		missing[string.gsub(string.match(said, "(%S+) is not written yet") :: string, "^%d+ ", "")] = true
		return true
	end
	return false
end

local sources: { [string]: string } = {}
local function run_name(path: string): string return (string.match(path, "([^/]+)%.luau$") or path) end
local function first_difference(a: { string }, b: { string }): string
	for i = 1, math.max(#a, #b) do if a[i] ~= b[i] then return `ligne {i} : {a[i]}  =>  {b[i]}` end end
	return ""
end

-- Bytecode, words, comments and a run: `text` has to say what `source` says.
local function same(r: Record, source: string, text: string, label: string, plays: boolean, modules: { [string]: string }?): boolean
	local want = bytecode.of(source)
	local got, why = bytecode.of(text)
	if not got then bad(r, `{label} : Luau ne lit pas le résultat`, why :: string, source); return false end
	local fine = true
	local original = source
	if want ~= got then
		-- The contract takes `["a"] = 1` for `a = 1`; the compiler builds these tables in two ways.
		local function plain(s: string): string
			return (string.gsub(s, "([{,;]%s*)%[%s*([\"'])([%a_][%w_]*)%2%s*%]%s*=", function(a, _, name) return if tokens.keyword(name) then nil else `{a}{name} =` end))
		end
		-- The first Luau written again has no comment inside a key.
		local tidy = r.fields.luau
		if tidy and bytecode.of(tidy) == want then source = tidy end
		want, got = bytecode.of(plain(source)), bytecode.of(plain(text))
		if want == got then count("only equal with named keys") end
	end
	if want ~= got then bad(r, `{label} : le programme a changé`, "bytecode différent", original); fine = false end
	source = original
	local a, notes_a = tokens.of(source)
	local b, notes_b = tokens.of(text)
	local words = tokens.differ(a, b)
	if words ~= "" then bad(r, `{label} : les mots ont changé`, words, source); fine = false end
	local notes = tokens.differ(notes_a, notes_b)
	if notes ~= "" then bad(r, `{label} : un commentaire a changé`, notes, source); fine = false end
	if plays then
		local x = world.run(run_name(r.name), source, sources)
		local y = world.run(run_name(r.name), text, modules)
		local change = first_difference(x, y)
		if change ~= "" then bad(r, `{label} : une autre exécution`, change, source); fine = false end
		count("runs")
		counts.lines = (counts.lines or 0) + #x
	end
	return fine
end

-- Refusals that the contract asks for.
local function allowed(source: string): boolean
	-- Luau stops at a zero byte.
	return string.find(source, "%f[%w_]luau%f[^%w_]") ~= nil or string.find(source, "%z") ~= nil
end

local STAGES = { "read_luau", "write_luau", "reread_luau", "write_blood", "read_blood", "proof" }
local NOTES = { "moved_luau", "moved_blood", "differs_luau", "differs_blood", "unstable_luau", "unstable_blood", "api" }

local function stages(r: Record, strict: boolean)
	for _, stage in STAGES do
		local said = r.fields[stage]
		if said and not absent(r, stage) and (strict or stage ~= "read_luau" and stage ~= "write_blood") then
			if string.find(said, "difference is not written yet", 1, true) then missing.difference = true
			else bad(r, `{stage} refuse : {kind_of(said)}`, said) end
		end
	end
	for _, note in NOTES do
		local said = r.fields[note]
		if not said then continue end
		if string.find(said, "is not written yet", 1, true) then missing.difference = true
		elseif note == "api" and missing.difference then continue
		else bad(r, `{note} : {if string.find(note, "moved") then string.gsub(kind_of(said), "text of (%w+): .*", "text of %1") else kind_of(said)}`, said) end
	end
end

local files, modules = {}, {}
local lists = files
for _, arg in process.args do if arg == "--sources" then lists = modules else table.insert(lists, arg) end end
for _, path in modules do sources[run_name(path)] = fs.readFile(path) end

local all: { Record } = {}
for _, path in files do for _, r in records.read(path) do table.insert(all, r) end end
-- Converted games load converted modules.
local through: { [string]: { [string]: string } } = { luau = table.clone(sources), back = table.clone(sources) }
for _, r in all do for key, map in through do if r.fields[key] then map[run_name(r.name)] = r.fields[key] end end end

for _, r in all do
	local f = r.fields
	local verb = string.match(r.name, "^(%w+) %d+$")
	if not r.whole then bad(r, "PLANTE", r.name, f.broken or f.source); continue end
	if verb == "changed" then
		count("trees")
		if f.read_luau then stages(r, true)
		elseif f.unwritable then count("changes that no program can say")
		elseif f.change and string.find(f.said, "is not written yet", 1, true) then missing.difference = true
		elseif f.change then
			local a, b = bytecode.of(f.before), bytecode.of(f.after)
			count("changes")
			-- A change that no longer compiles proves nothing.
			if a and b then
				local differ = a ~= b or tokens.differ((tokens.of(f.before)), (tokens.of(f.after))) ~= ""
				if differ then count("real") end
				if a ~= b and f.said == "" then bad(r, `difference ne voit pas : {kind_of(f.change)}`, f.change) end
				if not differ and f.said ~= "" and f.before == f.after then bad(r, "difference voit un changement dans deux textes égaux", f.said) end
			end
		end
		continue
	end
	if f.broken then
		count("damaged Blood")
		if f.broken_refused and not string.find(f.broken_refused, "is not written yet", 1, true) then
			count("damaged Blood refused")
			local line = tonumber(string.match(f.broken_refused, "^%d+")) :: number
			local _, last = string.gsub(f.broken, "\n", "")
			if line < 1 or line > last + 1 then bad(r, "Blood abîmé : ligne impossible", f.broken_refused, f.broken) end
		end
		if f.broken_differs and not string.find(f.broken_differs, "not written yet", 1, true) then bad(r, "Blood abîmé lu, puis écrit autrement", f.broken_differs, f.broken) end
		if f.broken_luau and not (bytecode.of(f.broken_luau)) then count("damaged Blood that gives bad Luau") end
	end
	local valid, why = bytecode.of(f.source)
	if verb == "damaged" then
		count("damaged Luau")
		local said = f.read_luau
		if absent(r, "read_luau") then continue end
		if valid then
			count("damaged but still valid")
			stages(r, not allowed(f.source))
			if f.luau then same(r, f.source, f.luau, "Luau → Luau", false) end
			if f.back then same(r, f.source, f.back, "Luau → Blood → Luau", false) end
		elseif said then
			count("damaged Luau refused")
			local line = tonumber(string.match(said, "^%d+")) :: number
			local _, last = string.gsub(f.source, "\n", "")
			if line < 1 or line > last + 1 then bad(r, "Luau abîmé : ligne impossible", said) end
			local official = tonumber(string.match(why :: string, "^(%d+)"))
			if official and official == line then count("same line as Luau") end
		else
			-- Read although Luau refuses it: harmless only if the result is refused too.
			count("read although invalid")
			for _, key in { "luau", "back" } do
				if f[key] and bytecode.of(f[key]) then bad(r, `un programme faux devient juste ({key})`, why :: string) end
			end
		end
		continue
	end
	if not valid then
		if string.find(r.name, "^[%a%s]+ %d+$") and verb ~= "programs" then count("too deep for Luau") else bad(r, "Luau ne lit pas la source", why :: string) end
		continue
	end
	if string.find(r.name, "^extrait") then
		count("short programs")
		if f.refuse then
			if not (f.read_luau or f.write_blood) then bad(r, "un programme à refuser est accepté", r.name) end
			continue
		end
		stages(r, true)
		if f.luau then same(r, f.source, f.luau, "Luau → Luau", false) end
		if f.back then same(r, f.source, f.back, "Luau → Blood → Luau", false) end
		continue
	end
	if verb == nil and string.find(r.name, " %d+$") then -- depth
		local n = tonumber(string.match(r.name, "%d+$")) :: number
		count("deep")
		-- 200 levels are promised for nesting, and long chains are not nesting.
		stages(r, n <= 90)
		if f.luau then same(r, f.source, f.luau, `{r.name}, Luau → Luau`, false) end
		if f.back then same(r, f.source, f.back, `{r.name}, Luau → Blood → Luau`, false) end
		if f.read_luau and n > 180 then print(`note {r.name} : {f.read_luau}`) end
		continue
	end
	stages(r, true)
	if verb == "programs" then count("programs") else count("files") end
	local plays = verb ~= nil or not string.find(r.name, "settings")
	local x = plays and world.run(run_name(r.name), f.source, sources) or {}
	if plays then
		-- Two runs of the same text must agree, or the bench proves nothing.
		local y = world.run(run_name(r.name), f.source, sources)
		local change = first_difference(x, y)
		if change ~= "" then bad(r, "banc : deux exécutions diffèrent", change) end
		if verb == nil then
			print(`file {#x} {r.name}`)
			for _, line in x do if string.find(line, "ERREUR", 1, true) and not string.find(r.name, "Errors") then bad(r, "banc : un exemple s'arrête", line) end end
		end
	end
	if f.luau then if same(r, f.source, f.luau, "Luau → Luau", plays, through.luau) then count("Luau proved") end end
	if f.back then if same(r, f.source, f.back, "Luau → Blood → Luau", plays, through.back) then count("Blood proved") end end
end

for name in sources do
	if not string.find(name, "%.%a+$") and not world.required[name] and #all > 0 then print(`BAD 1 banc : le module {name} n'est jamais chargé`) end
end
for stage in missing do print("missing " .. stage) end
for reason, w in worst do
	print(`BAD {w.times} {reason}\n  {w.name} : {w.detail}`)
	for line in string.gmatch(string.sub(w.source, 1, 700) .. "\n", "([^\n]*)\n") do print("  | " .. line) end
end
for what, n in counts do print(`count {n} {what}`) end
process.exit(if next(worst) then 1 else 0)
