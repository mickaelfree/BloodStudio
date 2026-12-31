local classes = require(script.Parent.Weapon)
local Weapon, Bow = classes.Weapon, classes.Bow
local dummy = { health = 60 }
local sword = Weapon.new("épée", 7)
local bow = Bow("arc", 10, 2)
print(sword:hit(dummy)) print(bow:hit(dummy))
print(bow:hit(dummy), bow:hit(dummy), bow.kind, bow.uses)
repeat local _, dead = sword:hit(dummy) until dead
print(dummy.health, sword.uses, rawget(bow, "kind"), getmetatable(bow) == Bow)
