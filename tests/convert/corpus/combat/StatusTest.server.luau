local S = require(script.Parent.StatusEffects)
local hero = { health = 100, shield = true }
S.apply(hero, S.Poison)
S.apply(hero, S.Shield)
S.apply(hero, S.Poison, 4)
for step = 1, 9 do
	S.step(.5)
	print(step, hero.health, hero.shield)
end
