local a = 1
local b = 2
print(a, b)
local t = { x = 1, y = { 1, 2, 3 } }
if a == b then print(t) else print("non") end
print(a + b, function(x) return x end)
