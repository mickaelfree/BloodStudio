local Players = game:GetService("Players")
local Rules = require(game.ReplicatedStorage.Rules)
local status = game.ReplicatedStorage.Status
local over = game.ReplicatedStorage.RoundOver
local rules = Rules.new("Sword fight")
_G.Kills = {}
shared.Ready = true

local function move(player, place)
	local character = player.Character or player.CharacterAdded:Wait()
	character:MoveTo(place.Position + Vector3.new(0, 5, 0))
end

while true do
	while #Players:GetPlayers() < 2 do
		status.Value = "Waiting for players"
		task.wait(1)
	end
	print(rules:describe())
	for _, player in Players:GetPlayers() do move(player, workspace.Arena) end
	for left = rules.times.round, 1, -1 do
		status.Value = "Round " .. left
		task.wait(1)
	end
	over:Fire(os.time())
	for left = rules.times.rest, 1, -1 do
		status.Value = `Rest {left}`
		wait(1)
	end
end
