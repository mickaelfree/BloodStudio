export type Id = number | string
local s = "a" .. 1 .. "b"
s ..= "c"
local n = 2 ^ 3
n ^= 2
n //= 3
print(n // 2, -n ^ 2, (-n) ^ 2, (s :: Tool).Name)
print(`{n} pièces à $5`, `{n}`, "ligne\nsuite", "\u{1F600}")
print(not s, not (s == n), s ~= n, s and n or 1)
