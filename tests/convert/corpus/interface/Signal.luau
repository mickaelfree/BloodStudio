--!strict
-- Petit signal maison.
export type Connection = { Disconnect: (self: Connection) -> (), Connected: boolean }
export type Signal<T...> = {
	Connect: (self: Signal<T...>, fn: (T...) -> ()) -> Connection,
	Fire: (self: Signal<T...>, T...) -> (),
	Wait: (self: Signal<T...>) -> T...,
}

local Signal = {}
Signal.__index = Signal

function Signal.new<T...>(): Signal<T...>
	return setmetatable({ _list = {} }, Signal) :: any
end

function Signal:Connect(fn)
	local connection = { Connected = true }
	self._list[connection] = fn
	function connection.Disconnect(c)
		c.Connected = false
		self._list[c] = nil
	end
	return connection
end

function Signal:Fire(...: any)
	for _, fn in pairs(self._list) do
		task.spawn(fn, ...)
	end
end

function Signal:Wait()
	local thread = coroutine.running()
	local c
	c = self:Connect(function(...)
		c:Disconnect()
		task.spawn(thread, ...)
	end)
	return coroutine.yield()
end

return Signal
