--!native
-- SPDX-License-Identifier: GPL-3.0-only
-- LZ4 blocks, as Roblox stores them. Lune only knows the LZ4 frame format.
local lz4 = {}

-- Strict: the block must fill exactly `size` bytes and use every input byte.
function lz4.unpack(text: string, size: number): string
	-- One input byte gives at most 255 output bytes.
	assert(size <= #text * 255, "bad LZ4 size")
	local input, last = buffer.fromstring(text), #text
	local out = buffer.create(size)
	local at, to = 0, 0
	local function more(count: number): number
		if count ~= 15 then return count end
		while true do
			assert(at < last, "LZ4 block is cut")
			local byte = buffer.readu8(input, at)
			at += 1
			count += byte
			if byte ~= 255 then return count end
		end
	end
	while true do
		assert(at < last, "LZ4 block is cut")
		local token = buffer.readu8(input, at)
		at += 1
		local literals = more(token // 16)
		assert(at + literals <= last and to + literals <= size, "LZ4 literals are out of range")
		buffer.copy(out, to, input, at, literals)
		at += literals
		to += literals
		if at == last then break end
		assert(at + 2 <= last, "LZ4 block is cut")
		local offset = buffer.readu16(input, at)
		at += 2
		local length = more(token % 16) + 4
		assert(offset > 0 and offset <= to and to + length <= size, "LZ4 match is out of range")
		if offset >= length then
			buffer.copy(out, to, out, to - offset, length)
			to += length
		else
			for _ = 1, length do
				buffer.writeu8(out, to, buffer.readu8(out, to - offset))
				to += 1
			end
		end
	end
	assert(to == size, "wrong LZ4 size")
	return buffer.tostring(out)
end

function lz4.pack(text: string): string
	local size = #text
	local input = buffer.fromstring(text)
	local parts: { string } = {}
	local function rest(count: number): string
		if count < 15 then return "" end
		count -= 15
		return string.rep("\255", count // 255) .. string.char(count % 255)
	end
	local seen: { [number]: number } = {}
	local start, at = 0, 0
	-- The last match starts 12 bytes before the end, the last 5 bytes are literals.
	while at < size - 12 do
		local key = buffer.readu32(input, at)
		local from = seen[key]
		seen[key] = at
		if from and at - from < 65536 then
			local length = 4
			while at + length < size - 5 and buffer.readu8(input, from + length) == buffer.readu8(input, at + length) do length += 1 end
			local literals = at - start
			table.insert(parts, string.char(math.min(literals, 15) * 16 + math.min(length - 4, 15)) .. rest(literals)
				.. string.sub(text, start + 1, at) .. string.pack("<I2", at - from) .. rest(length - 4))
			at += length
			start = at
		else
			at += 1
		end
	end
	table.insert(parts, string.char(math.min(size - start, 15) * 16) .. rest(size - start) .. string.sub(text, start + 1))
	return table.concat(parts)
end

return lz4
