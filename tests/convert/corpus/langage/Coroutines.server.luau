local function range(n)
	return coroutine.wrap(function()
		for i = 1, n do coroutine.yield(i, i * i) end
	end)
end
for i, sq in range(4) do print(i, sq) end

local co = coroutine.create(function(a, b)
	print("départ", a, b)
	local c = coroutine.yield(a + b)
	local d, e = coroutine.yield(c * 2)
	return d + e
end)
print(coroutine.resume(co, 1, 2))
print(coroutine.status(co), coroutine.resume(co, 10))
print(coroutine.resume(co, 3, 4))
print(coroutine.status(co), coroutine.resume(co))
print(coroutine.isyieldable(), coroutine.close(coroutine.create(print)))

-- Producteur et consommateur
local producer = coroutine.wrap(function() local n = 0 while true do n += 1 coroutine.yield(if n % 3 == 0 then nil else n) end end)
local got = {}
repeat local v = producer(); got[#got + 1] = v until v == nil
print(got)
