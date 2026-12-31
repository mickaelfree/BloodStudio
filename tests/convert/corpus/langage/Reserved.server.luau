-- Des noms permis en Luau et réservés en Blood.
local match, let, fn, pub = 1, 2, 3, 4
local match_ = 5
local use, view, struct, enum = { impl = 1 }, { fn = function() return "fn" end }, "s", "e"
local type_ = type(match)
print(match, let, fn, pub, match_, use.impl, view.fn(), struct .. enum, type_)
local type = "un nom"
local export, continue = 1, 2
export += 1
continue = continue + export
print(type, export, continue)
local t = { match = 1, type = 2, continue = 3, ["end"] = 4, ["nil"] = 5, ["a-b"] = 6, _ = 7, self = 8 }
print(t.match, t.type, t.continue, t["end"], t["nil"], t["a-b"], t._, t.self)
local function loop(is: number, as: number, ...) return is, as, ... end
print(loop(1, 2, 3))
local Table, Vec, Option, main, module = {}, {}, {}, 1, 2
Table.x, Vec.y, Option.z = 1, 2, 3
print(Table.x + Vec.y + Option.z, main, module)
local f64, str, bool, Some, None = 1, "s", true, 2, 3
print(f64, str, bool, Some, None)
for mut, move in { 5, 6 } do print(mut, move) end
