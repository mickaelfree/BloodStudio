local function count(...) return select("#", ...) end
local function pack2(...) return { n = select("#", ...), ... } end
local function tail(_, ...) return ... end
local function none() end

print(count(), count(nil), count(nil, nil), count(none()), count((none())))
print(count(tail(1, 2, 3)), count((tail(1, 2, 3))), count(tail(1, 2, 3), 9))
print(pack2(1, nil, 3))
local t = { tail(0, "a", "b"), tail(0, "c", "d") }
print(#t, t)
local u = { (tail(0, "a", "b")) }
print(#u, #{ tail(0, 1, 2), nil })
local a, b, c = tail(0, 1, 2)
print(a, b, c)
a, b, c = (tail(0, 1, 2))
print(a, b, c)
local function pass(...) return (...) end
print(pass(1, 2), (pass(3, 4)))
print((select("#", ...)), ...)
print(table.unpack({ 1, 2, 3 }, 2))
