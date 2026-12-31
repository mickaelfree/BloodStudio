local x = 1
do
	local x = x + 1
	print(x)
	do local x = x * 10; print(x) end
end
print(x)
local function f() return x end
local x = "autre"
print(f(), x)
-- La condition de repeat voit le corps
local i = 0
repeat local done = i >= 3; i += 1 until done
print(i)
local function fact(n) return if n <= 1 then 1 else n * fact(n - 1) end
local g = function(n) return n and fact(n) end
print(fact(10), g(5))
local h; h = function(n) if n == 0 then return "bas" end return h(n - 1) end
print(h(20))
for i = 1, 3 do local i = i * 2; if i == 4 then continue end print(i) end
local fns = {}
for i = 1, 3 do fns[i] = function() i += 1 return i end end
print(fns[1](), fns[1](), fns[2]())
local a = {}
local i = 1
i, a[i] = i + 1, 20
print(i, a)
