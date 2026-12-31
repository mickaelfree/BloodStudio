--!strict
-- A pure Luau event that reuses one idle thread.
type Handler<T...> = (T...) -> ()
export type Event<T...> = { Fire: (Event<T...>, T...) -> (), Connect: (Event<T...>, Handler<T...>) -> () -> () }

local idle: thread? = nil
local function work(fn, ...)
	local mine = idle
	idle = nil
	fn(...)
	idle = mine
end
local function loop()
	while true do
		work(coroutine.yield())
	end
end

local Event = {}
Event.__index = Event
function Event.new()
	return setmetatable({ handlers = {} }, Event)
end
function Event:Connect(fn)
	self.handlers[fn] = true
	return function()
		self.handlers[fn] = nil
	end
end
function Event:Fire(...)
	for fn in self.handlers do
		if not idle then
			idle = coroutine.create(loop)
			coroutine.resume(idle :: thread)
		end
		task.spawn(idle :: thread, fn, ...)
	end
end
return Event
