print(0.1 + 0.2, 1 / 3, 2 ^ 53, 2 ^ 53 + 1, 9007199254740993)
print(1e308 * 10, -1e308 * 10, 0 / 0 ~= 0 / 0, -0, 0 / -1)
print(0xff, 0XFF, 0x1_0, 0b1111_0000, 1e+3, 1E3, 100000000000000000000)
print(5 // 0, -5 // 0, 5 % 0 ~= 5 % 0, 5.5 % 2)
print(math.pi, math.huge, -math.huge, 3.14159265358979)
print(tonumber("0x1f"), tonumber("z", 36), tonumber("  12  "), tonumber("1e1"), tonumber(""))
print(1.0, 1.50, 00.5, 1e0, 123456789012)
print(bit32.band(0xF0, 0x3C), bit32.lshift(1, 31), bit32.bnot(0))
local n = 10
n += 5; n -= 1; n *= 2; n /= 4; n %= 5; n ^= 2; n //= 3
print(n)
local t = { v = 1 }
local function get() print("une fois") return t end
get().v += 1
get()["v"] ..= "x"
print(t.v)
