--!strict
local Inventory = {}
Inventory.__index = Inventory

export type Slot = { id: string, count: number }
export type Inventory = typeof(setmetatable({} :: { slots: { Slot }, size: number }, Inventory))

function Inventory.new(size: number?): Inventory
	return setmetatable({ slots = {}, size = size or 10 }, Inventory)
end

function Inventory.add(self: Inventory, id: string, count: number): number
	for _, slot in self.slots do
		if slot.id == id then
			local take = math.min(count, 64 - slot.count)
			slot.count += take
			count -= take
			if count == 0 then return 0 end
		end
	end
	while count > 0 and #self.slots < self.size do
		local take = math.min(count, 64)
		table.insert(self.slots, { id = id, count = take })
		count -= take
	end
	return count
end

function Inventory:remove(id: string, count: number): boolean
	if self:count(id) < count then return false end
	for i = #self.slots, 1, -1 do
		local slot = self.slots[i]
		if slot.id ~= id then continue end
		local take = math.min(count, slot.count)
		slot.count -= take; count -= take
		if slot.count == 0 then table.remove(self.slots, i) end
		if count == 0 then break end
	end
	return true
end

function Inventory:count(id: string): number
	local total = 0
	for _, slot in self.slots do total += if slot.id == id then slot.count else 0 end
	return total
end

function Inventory.__len(self: Inventory) return #self.slots end
function Inventory.__tostring(self: Inventory)
	local parts = {}
	for i, s in self.slots do parts[i] = `{s.id}x{s.count}` end
	return "[" .. table.concat(parts, ", ") .. "]"
end

return Inventory
