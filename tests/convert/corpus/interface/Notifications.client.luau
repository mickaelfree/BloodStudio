local remotes = game.ReplicatedStorage.Remotes
local QUEUE, showing = {}, false
local COLORS = { [true] = "vert", [false] = "rouge" }

local function pump()
	if showing then return end
	showing = true
	while QUEUE[1] do
		local item = table.remove(QUEUE, 1)
		print(`[{COLORS[item.ok] or "gris"}] {item.text}`)
		task.wait(item.time)
	end
	showing = false
end

remotes.Notify.OnClientEvent:Connect(function(ok, text, time)
	QUEUE[#QUEUE + 1] = { ok = ok, text = tostring(text), time = tonumber(time) or .25 }
	pump()
end)
