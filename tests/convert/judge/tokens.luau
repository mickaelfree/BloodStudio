-- SPDX-License-Identifier: GPL-3.0-only
-- Words of a Luau text, to compare what bytecode does not hold: types, `--!`
-- lines and comments. Independent from studio/convert. The input compiles.
local tokens = {}

local PLAIN = { n = "\n", t = "\t", a = "\a", b = "\b", f = "\f", r = "\r", v = "\v" }

local function decode(text: string): string
	text = string.gsub(text, "\r\n", "\n")
	if not string.find(text, "\\", 1, true) then return text end
	local out, at = {}, 1
	while at <= #text do
		local c = string.sub(text, at, at)
		if c ~= "\\" then
			local stop = string.find(text, "\\", at, true) or #text + 1
			table.insert(out, string.sub(text, at, stop - 1))
			at = stop
			continue
		end
		local e = string.sub(text, at + 1, at + 1)
		at += 2
		if PLAIN[e] then table.insert(out, PLAIN[e])
		elseif e == "x" then table.insert(out, string.char(tonumber(string.sub(text, at, at + 1), 16) :: number)); at += 2
		elseif e == "z" then at = string.find(text, "%S", at) or #text + 1
		elseif e == "u" then
			local code, stop = string.match(text, "^{(%x+)}()", at)
			table.insert(out, utf8.char(tonumber(code, 16) :: number))
			at = stop :: any
		elseif string.find(e, "%d") then
			local code, stop = string.match(text, "^(%d%d?%d?)()", at - 1)
			table.insert(out, string.char(tonumber(code) :: number))
			at = stop :: any
		else table.insert(out, e) end
	end
	return table.concat(out)
end

local THREE = { ["..."] = true, ["..="] = true, ["//="] = true }
local TWO = { [".."] = true, ["=="] = true, ["~="] = true, ["<="] = true, [">="] = true, ["::"] = true, ["->"] = true, ["//"] = true,
	["+="] = true, ["-="] = true, ["*="] = true, ["/="] = true, ["%="] = true, ["^="] = true }
local SKIP = { ["("] = true, [")"] = true, [";"] = true, [","] = true }

local KEYWORDS = " and break do else elseif end false for function if in local nil not or repeat return then true until while "
function tokens.keyword(name: string): boolean return string.find(KEYWORDS, ` {name} `, 1, true) ~= nil end

-- Words without brackets and separators, then the lines of all comments, sorted.
function tokens.of(source: string): ({ string }, { string })
	local raw: { string }, notes: { string } = {}, {}
	local at, size = 1, #source
	local holes = {} -- open `{` inside interpolated strings
	local function piece(from: number)
		local stop = from
		while true do
			local c = string.sub(source, stop, stop)
			if c == "\\" then
				-- The brace of `\u{…}` opens nothing.
				stop += if string.sub(source, stop + 1, stop + 2) == "u{" then 3 else 2
			elseif c == "`" or c == "{" or c == "" then
				table.insert(raw, "'" .. decode(string.sub(source, from, stop - 1)))
				if c == "{" then table.insert(holes, 0) end
				if c == "{" then table.insert(raw, "`{") end
				at = stop + 1
				return
			else stop += 1 end
		end
	end
	while true do
		at = string.find(source, "%S", at) or size + 1
		if at > size then break end
		local c = string.sub(source, at, at)
		local two, three = string.sub(source, at, at + 1), string.sub(source, at, at + 2)
		if two == "--" then
			local level = string.match(source, "^%[(=*)%[", at + 2)
			local text
			if level then
				local close = "]" .. level .. "]"
				local stop = string.find(source, close, at + 4 + #level, true) :: number
				text = string.sub(source, at + 4 + #level, stop - 1)
				at = stop + #close
			else
				local stop = string.find(source, "[\r\n]", at) or size + 1
				text = string.sub(source, at + 2, stop - 1)
				at = stop
			end
			for line in string.gmatch(text, "[^\r\n]+") do
				line = string.match(line, "^%s*(.-)%s*$") :: string
				if line ~= "" then table.insert(notes, line) end
			end
		elseif string.find(c, "[%a_\128-\255]") then
			local text, stop = string.match(source, "^([%w_\128-\255]+)()", at)
			table.insert(raw, text :: string)
			at = stop :: any
		elseif string.find(source, "^%.?%d", at) then
			local text, stop = string.match(source, "^(0[xX][%x_]*)()", at)
			if not text then text, stop = string.match(source, "^(0[bB][%w_]*)()", at) end
			if not text then text, stop = string.match(source, "^([%d%._]+[eE][%+%-]?[%d_]+)()", at) end
			if not text then text, stop = string.match(source, "^([%w%._]+)()", at) end
			table.insert(raw, "#" .. tostring(tonumber((string.gsub(text :: string, "_", "")))))
			at = stop :: any
		elseif c == '"' or c == "'" then
			local stop = at + 1
			while string.sub(source, stop, stop) ~= c do
				stop += if string.sub(source, stop, stop) == "\\" then 2 else 1
				assert(stop <= size)
			end
			table.insert(raw, "'" .. decode(string.sub(source, at + 1, stop - 1)))
			at = stop + 1
		elseif string.find(source, "^%[=*%[", at) then
			local level = string.match(source, "^%[(=*)%[", at) :: string
			local close = "]" .. level .. "]"
			local stop = string.find(source, close, at + 2 + #level, true) :: number
			local text = string.gsub(string.sub(source, at + 2 + #level, stop - 1), "\r\n", "\n")
			table.insert(raw, "'" .. string.gsub(text, "^\n", ""))
			at = stop + #close
		elseif c == "`" then piece(at + 1)
		elseif c == "}" and holes[#holes] == 0 then
			table.remove(holes)
			table.insert(raw, "}`")
			piece(at + 1)
		else
			if #holes > 0 then holes[#holes] += if c == "{" then 1 elseif c == "}" then -1 else 0 end
			local token = if THREE[three] then three elseif TWO[two] then two else c
			table.insert(raw, token)
			at += #token
		end
	end
	-- `a{"b"}c` says the same as `abc`, inside out.
	local at_hole = 1
	while at_hole <= #raw do
		if raw[at_hole] == "`{" and raw[at_hole + 2] == "}`" and string.sub(raw[at_hole + 1], 1, 1) == "'" then
			raw[at_hole - 1] ..= string.sub(raw[at_hole + 1], 2) .. string.sub(raw[at_hole + 3], 2)
			for _ = 1, 4 do table.remove(raw, at_hole) end
			at_hole = math.max(1, at_hole - 2)
		else at_hole += 1 end
	end
	-- One way to write what the contract calls equal.
	local out: { string } = {}
	local i = 1
	while i <= #raw do
		local token, before = raw[i], raw[i - 1]
		if token == "[" and raw[i + 2] == "]" and string.find(raw[i + 1], "^'[%a_][%w_]*$") then
			if not (before == "{" or before == "," or before == ";") then table.insert(out, ".") end
			table.insert(out, string.sub(raw[i + 1], 2))
			i += 3
			continue
		end
		if token == "else" and raw[i + 1] == "if" then
			table.insert(out, "elseif")
			i += 2
			continue
		end
		if token == "function" and raw[i + 1] ~= "(" and raw[i + 1] ~= "<" and before ~= "local" then
			-- `function a.b:c(x)` is `a.b.c = function(self, x)`
			i += 1
			local method = false
			while raw[i] ~= "(" and raw[i] ~= "<" do
				if raw[i] == ":" then method = true end
				table.insert(out, if raw[i] == ":" then "." else raw[i])
				i += 1
			end
			table.insert(out, "=")
			table.insert(out, token)
			while raw[i] ~= "(" do
				if raw[i] ~= "," then table.insert(out, raw[i]) end
				i += 1
			end
			if method then table.insert(out, "self") end
			continue
		end
		if token == "=" and raw[i + 1] == "nil" then
			-- `local x: T = nil`, up to the word `local`, with nothing else to assign.
			local j = i - 1
			while j > 0 and raw[j] ~= "local" and raw[j] ~= "=" and i - j < 4000 do
				-- Two names side by side are two statements.
				local word, after = string.find(raw[j], "^[%a_]"), string.find(raw[j + 1], "^[%a_]")
				if (word and after) or (word and tokens.keyword(raw[j]) and raw[j] ~= "nil" and raw[j] ~= "true" and raw[j] ~= "false") then break end
				j -= 1
			end
			local next = raw[i + 2]
			if raw[j] == "local" and (next == nil or string.find(next, "^[%a_]") and next ~= "and" and next ~= "or" or next == ";") then
				i += 2
				continue
			end
		end
		if token == "\"" or not SKIP[token] then table.insert(out, token) end
		i += 1
	end
	table.sort(notes)
	return out, notes
end

-- Where do two lists differ? Empty: nowhere.
function tokens.differ(a: { string }, b: { string }): string
	for i = 1, math.max(#a, #b) do
		if a[i] ~= b[i] then
			return `{table.concat(a, " ", math.max(1, i - 3), math.min(#a, i + 3))}  =>  {table.concat(b, " ", math.max(1, i - 3), math.min(#b, i + 3))}`
		end
	end
	return ""
end

return tokens
