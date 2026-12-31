-- SPDX-License-Identifier: GPL-3.0-only
-- The strongest proof: the official Luau compiler gives the same bytecode for
-- both texts, in code that never runs too. Only line numbers are ignored.
local luau = require("@lune/luau")

local bytecode = {}
local SETTINGS = { optimizationLevel = 1 :: any, debugLevel = 0 :: any, coverageLevel = 0 :: any }

-- The bytecode without line numbers, or nil and the compiler's message.
function bytecode.of(source: string): (string?, string?)
	local ok, code = pcall(luau.compile, source, SETTINGS)
	if not ok then return nil, string.match(tostring(code), "syntax error: ([^\n]*)") or tostring(code) end
	local b = buffer.fromstring(code)
	local at = 0
	local function byte(): number
		at += 1
		return buffer.readu8(b, at - 1)
	end
	local function int(): number
		local value, shift = 0, 1
		while true do
			local x = byte()
			value += (x % 128) * shift
			if x < 128 then return value end
			shift *= 128
		end
	end
	local out = {}
	assert(byte() == 14, "unknown bytecode version: update tests/convert/judge/bytecode.luau")
	byte()
	for _ = 1, int() do local n = int(); at += n end
	while byte() ~= 0 do int() end
	local kept = 0
	for _ = 1, int() do
		table.insert(out, string.sub(code, kept + 1, at))
		-- The size depends on the line number too.
		local size = int()
		kept = at
		local stop = at + size
		at += 5
		-- Hints for native code: a method's `self` has one, a plain `self` has none.
		-- Types are compared as words.
		table.insert(out, string.sub(code, kept + 1, at))
		local types = int()
		at += types
		kept = at
		local count = int()
		at += count * 4
		for _ = 1, int() do
			local kind = byte()
			if kind == 1 then at += 1
			elseif kind == 2 then at += 8
			elseif kind == 3 or kind == 6 then int()
			elseif kind == 4 then at += 4
			elseif kind == 5 then for _ = 1, int() do int() end
			elseif kind == 7 then at += 16
			elseif kind == 8 then for _ = 1, int() do int(); at += 4 end
			elseif kind == 9 then byte(); int()
			else assert(kind == 0, "unknown constant") end
		end
		for _ = 1, int() do int() end
		table.insert(out, string.sub(code, kept + 1, at))
		-- Then come the line, the names, and what inlining would cost: no code.
		assert(at < stop)
		at, kept = stop, stop
	end
	table.insert(out, string.sub(code, kept + 1))
	return table.concat(out), nil
end

return bytecode
