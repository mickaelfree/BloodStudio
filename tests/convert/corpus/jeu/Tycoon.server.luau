local Tycoon = {}
Tycoon.__index = Tycoon
local instances = 0

function Tycoon.new(owner)
	instances += 1
	local self = setmetatable({ owner = owner, id = instances, money = 0, droppers = {}, buttons = {} }, Tycoon)
	self:addDropper(1, 1)
	return self
end

function Tycoon:addDropper(value: number, every: number)
	table.insert(self.droppers, { value = value, every = every, next = every })
	return self
end

function Tycoon:tick(t)
	for _, d in self.droppers do
		while d.next <= t do
			self.money += d.value
			d.next += d.every
		end
	end
end

function Tycoon:buy(cost, action, ...)
	if self.money < cost then return false, cost - self.money end
	self.money -= cost
	self[action](self, ...)
	return true
end

local ty = Tycoon.new("Ana")
for t = 1, 12 do
	ty:tick(t)
	if t % 4 == 0 then print(t, ty:buy(6, "addDropper", 3, 2)) end
end
print(ty.money, #ty.droppers, ty.id)
