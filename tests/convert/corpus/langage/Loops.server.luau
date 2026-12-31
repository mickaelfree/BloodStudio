for i = 10, 1, -3 do print(i) end
for i = 1, 0 do print("jamais", i) end
for x = 0, 1, 0.25 do print(x) end
print(pcall(function() for i = 1, "x" :: any do print(i) end end))
local t = { 10, 20, nil, 40, k = "v" }
for i, v in ipairs(t) do print(i, v) end
local n = 0
for _ in pairs(t) do n += 1 end
print(n)
for k, v in next, { "a", "b" } do print(k, v) end
local function iter(s, c) if c < s then return c + 1 end return nil end
for i in iter, 3, 0 do print(i) end
for a in setmetatable({}, { __iter = function() return next, { "z" } end }) do print(a) end
while n > 0 do n -= 1 if n == 2 then break elseif n % 2 == 1 then continue end print("n", n) end
local r = 0
repeat r += 1 if r == 2 then continue end if r > 4 then break end until r > 10
print(r)
while true do while true do break end break end
