local ReplicatedStorage = game:GetService("ReplicatedStorage")
local Players = game:GetService("Players")
local Items = require(ReplicatedStorage.Items)

local remotes = ReplicatedStorage:WaitForChild("Remotes")
local buy = remotes:WaitForChild("Buy")
local money = {}
local cooldown = {}

local function reply(player, ok, message, ...)
	remotes.Notify:FireClient(player, ok, string.format(message, ...))
end

buy.OnServerEvent:Connect(function(player, action, id, count)
	-- Ne jamais croire le client.
	if type(action) ~= "string" or type(id) ~= "string" then return end
	count = if typeof(count) == "number" and count == count then math.clamp(math.floor(count), 1, 99) else 1
	local now = os.clock()
	if (cooldown[player] or -math.huge) > now - 0.2 then
		return reply(player, false, "Trop vite !")
	end
	cooldown[player] = now

	local item = Items[id]
	if not item then
		reply(player, false, "Objet inconnu : %q", id)
	elseif action == "acheter" then
		local cost = item.prix * count
		if money[player] and money[player] >= cost then
			money[player] -= cost
			reply(player, true, "%d x %s", count, item.nom)
		else
			reply(player, false, "Il manque %d pièces", cost - (money[player] or 0))
		end
	elseif action == "vendre" then
		money[player] = (money[player] or 0) + item.prix * count // 2
		reply(player, true, "Vendu ! Total : %d", money[player])
	else
		error("action " .. action)
	end
end)

Players.PlayerAdded:Connect(function(p) money[p] = 60 end)
Players.PlayerRemoving:Connect(function(p) money[p], cooldown[p] = nil end)
