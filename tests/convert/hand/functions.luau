local function sum(a: number, b: number?, ...): number
	local x, y = ...
	return a + (b or 0) + #{ ... } + (x or 0)
end
local double = function(x) return x * 2 end
local nothing = function() end
local typed = function(a: { string }, b: any): boolean return a[1] == b end
local function many(): (number, ...string) return 1, "a", "b" end
local one = (many())
local a, b = many()
print(sum(1, 2, 3), double(2), nothing(), typed({ one }, a), b)
pcall(function() error("x") end)
local up
up = function() return up end
