-- Crée les remotes à partir d'une description, et vérifie les arguments.
local folder = Instance.new("Folder")
folder.Name = "Remotes"
local spec = {
	Trade = { "string", "number" },
	Emote = { "string" },
}
local handlers = {}
function handlers.Trade(player, id, n) return `{player.Name} échange {n} {id}` end
function handlers.Emote(_, name) return "danse " .. name end

for _, name in { "Emote", "Trade" } do
	local types = spec[name]
	local remote = Instance.new("RemoteEvent")
	remote.Name = name
	remote.Parent = folder
	remote.OnServerEvent:Connect(function(player, ...)
		local args = table.pack(...)
		for i, want in types do
			if typeof(args[i]) ~= want then
				warn(`{name} : argument {i}, {typeof(args[i])} au lieu de {want}`)
				return
			end
		end
		print(handlers[name](player, ...))
	end)
end
local ask = Instance.new("RemoteFunction", folder)
ask.Name = "Ask"
ask.OnServerInvoke = function(player, what, ...)
	return what == "acheter" and select("#", ...) or nil, player.UserId
end
folder.Parent = game:GetService("ReplicatedStorage")
