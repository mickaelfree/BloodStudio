local Vec = {}
Vec.__index = Vec
local function vec(x, y) return setmetatable({ x = x, y = y }, Vec) end
Vec.__add = function(a, b) return vec(a.x + b.x, a.y + b.y) end
Vec.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y) end
Vec.__mul = function(a, b)
	if type(a) == "number" then return vec(a * b.x, a * b.y) end
	if type(b) == "number" then return vec(a.x * b, a.y * b) end
	return a.x * b.x + a.y * b.y
end
Vec.__unm = function(a) return vec(-a.x, -a.y) end
Vec.__eq = function(a, b) return a.x == b.x and a.y == b.y end
Vec.__lt = function(a, b) return a:length() < b:length() end
Vec.__le = function(a, b) return not (b < a) end
Vec.__concat = function(a, b) return tostring(a) .. "|" .. tostring(b) end
Vec.__idiv = function(a, n) return vec(a.x // n, a.y // n) end
Vec.__call = function(self, k) return self[k] end
Vec.__tostring = function(a) return `({a.x}, {a.y})` end
function Vec:length() return (self.x ^ 2 + self.y ^ 2) ^ 0.5 end

local a, b = vec(3, 4), vec(1, 2)
print(tostring(a + b * 2), tostring(-a), a * b, 2 * b == vec(2, 4))
print(a < b, a <= b, a > b, a ~= b, a .. b, "x" .. a)
print(a "x", a("y"), tostring(a // 2), a:length())
print(tostring(-a - b), -a.x ^ 2, (-a.x) ^ 2)
