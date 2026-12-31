local StateMachine = {}
StateMachine.__index = StateMachine

function StateMachine.new(states, first)
	return setmetatable({ states = states, name = first, time = 0, history = { first } }, StateMachine)
end

function StateMachine:change(name, ...)
	local old, new = self.states[self.name], self.states[name]
	if not new then error(`état inconnu {name}`, 2) end
	if old.leave then old.leave(self, name) end
	self.name, self.time = name, 0
	table.insert(self.history, name)
	return new.enter and new.enter(self, ...)
end

function StateMachine:update(dt, ctx)
	self.time += dt
	local state = self.states[self.name]
	local next_ = state.update and state.update(self, ctx)
	if next_ then self:change(next_, ctx) end
	return self.name
end

return StateMachine
