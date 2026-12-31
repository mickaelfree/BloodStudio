-- Classe de base, puis une classe qui en hérite.
local Weapon = {}
Weapon.__index = Weapon
Weapon.kind = "arme"

function Weapon.new(name, damage)
	local self = setmetatable({}, Weapon)
	self.name = name
	self.damage = damage
	self.uses = 0
	return self
end

function Weapon:hit(target)
	self.uses += 1
	local amount = self:roll()
	target.health = math.max(0, target.health - amount)
	return amount, target.health == 0
end

function Weapon:roll() return self.damage end

local Bow = setmetatable({}, { __index = Weapon, __call = function(class, ...) return class.new(...) end })
Bow.__index = Bow

function Bow.new(name, damage, arrows)
	local self = Weapon.new(name, damage)
	self.arrows = arrows
	return setmetatable(self, Bow)
end

function Bow:roll()
	if self.arrows <= 0 then return 0 end
	self.arrows -= 1
	return Weapon.roll(self) * 1.5
end

return { Weapon = Weapon, Bow = Bow }
