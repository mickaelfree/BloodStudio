local empty = {}
local named = { a = 1, match = 2, sub = { x = { 1, 2, "trois" } } }
local mixed = { [1] = "un", ["a b"] = true, 5, [named] = nil, ok = function(a) return a end }
named.a += 1
named["b c"] = mixed[1]
local first, second = { 1, 2 }, #mixed
named.a, named.b = named.b, named.a
return empty
