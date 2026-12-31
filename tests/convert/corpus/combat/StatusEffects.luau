--!strict
type Effect = {
	name: string,
	duration: number,
	onTick: ((target: any, dt: number) -> ())?,
	onEnd: ((target: any) -> ())?,
}

type Active = { effect: Effect, left: number }

local StatusEffects = {}
local active: { [any]: { Active } } = {}

StatusEffects.Poison = {
	name = "poison",
	duration = 3,
	onTick = function(target, dt) target.health -= 5 * dt end,
} :: Effect

StatusEffects.Shield = { name = "bouclier", duration = 2, onEnd = function(target) target.shield = nil end } :: Effect

function StatusEffects.apply(target: any, effect: Effect, seconds: number?)
	local list = active[target]
	if not list then list = {}; active[target] = list end
	for _, entry in list do
		if entry.effect == effect then
			entry.left = math.max(entry.left, seconds or effect.duration)
			return
		end
	end
	table.insert(list, { effect = effect, left = seconds or effect.duration })
end

function StatusEffects.step(dt: number)
	for target, list in active do
		for i = #list, 1, -1 do
			local entry = list[i]
			local tick_ = entry.effect.onTick
			if tick_ then tick_(target, dt) end
			entry.left -= dt
			if entry.left <= 0 then
				table.remove(list, i);
				(entry.effect.onEnd or function() end)(target)
			end
		end
		if #list == 0 then active[target] = nil end
	end
end

return StatusEffects
