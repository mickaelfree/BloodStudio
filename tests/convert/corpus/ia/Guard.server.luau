local StateMachine = require(script.Parent.StateMachine)
local guard
guard = StateMachine.new({
	idle = { update = function(m, ctx) if ctx.distance < 10 then return "chase" elseif m.time > 2 then return "patrol" end end },
	patrol = {
		enter = function(self) self.point = (self.point or 0) % 3 + 1; print("vers le point", self.point) end,
		update = function(self, ctx) return ctx.distance < 10 and "chase" or (self.time > 1 and "idle" or nil) end,
	},
	chase = { enter = function() print("halte !") end, leave = function(_, to) print("abandon, puis " .. to) end,
		update = function(self, ctx) return ctx.distance > 20 and "idle" or nil end },
}, "idle")
for _, d in { 50, 50, 50, 50, 50, 5, 15, 25, 30 } do guard:update(1, { distance = d }) end
print(table.concat(guard.history, " > "))
print(pcall(guard.change, guard, "dormir"))
