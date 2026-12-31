local Players = game:GetService("Players")
local commands = {}
local PREFIX = "/"
local ADMINS = { [33] = "chef" }

local function register(names, minimum, run)
	for name in names:gmatch("%S+") do commands[name] = { run = run, minimum = minimum } end
end

register("aide help", 0, function(player)
	local list = {}
	for name in commands do list[#list + 1] = PREFIX .. name end
	table.sort(list)
	return table.concat(list, " ")
end)
register("donner give", 1, function(player, who, amount)
	local n = tonumber(amount)
	if not (who and n) then return "usage : /donner NOM NOMBRE" end
	for _, p in Players:GetPlayers() do
		if p.Name:lower():sub(1, #who) == who:lower() then
			p:SetAttribute("Coins", (p:GetAttribute("Coins") or 0) + n)
			return `{n} pièces pour {p.Name}`
		end
	end
	return "personne"
end)

Players.PlayerAdded:Connect(function(player)
	local rank = ADMINS[player.UserId] and 1 or 0
	player.Chatted:Connect(function(message)
		local name, rest = message:match("^" .. PREFIX .. "(%S+)%s*(.*)$")
		local command = name and commands[name]
		if not command then return end
		if rank < command.minimum then return print("refusé") end
		print(name, "→", command.run(player, table.unpack(rest:split(" "))))
	end)
end)
