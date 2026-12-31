-- Point ou deux-points : la règle la plus délicate du contrat.
local lib = { twice = function(x) return x * 2 end, sub = { inc = function(x) return x + 1 end } }
function lib:me() return self == lib end
print(lib.twice(4), lib.sub.inc(1), lib:me(), lib.me(lib))
local function make() return lib end
local other = make()
print(other.twice(5), other:me(), other.sub.inc(3), make().twice(6), make():me())
local s = "abc"
print(s:upper(), string.upper(s), ("x"):rep(2), s.len(s), #s:sub(2))
do
	local string = { upper = function(x) return "faux " .. tostring(x) end, me = function(self) return self ~= nil end }
	print(string.upper("a"), string:me())
end
do
	local math = make()
	print(math.twice(1), math:me())
end
local function param(lib, math) return lib.twice(1), math.max(1, 2), lib:me() end
print(param(lib, math))
for _, lib in { lib } do print(lib.twice(8), lib:me()) end
lib = make()
print(lib.twice(9), lib:me())
local alias = lib
print(alias.twice(2), (alias).twice(2), (alias.twice)(2), alias["twice"](2))
local t = {} t.f = print t.f("a") t["f"]("b") t.f "c" t.f { 1 }
