local Players = game:GetService("Players")
local status = Instance.new("StringValue")
status.Name = "Status"
status.Parent = game.ReplicatedStorage
local PHASES = { { "Attente", 3 }, { "Manche", 5 }, { "Résultats", 2 } }

local function countdown(label, seconds)
	for left = seconds, 1, -1 do
		status.Value = `{label} : {left} s`
		task.wait(1)
	end
end

local round = 0
while round < 2 do
	round += 1
	for i, phase in PHASES do
		local label, seconds = table.unpack(phase)
		if i == 2 and #Players:GetPlayers() < 1 then
			status.Value = "Pas assez de joueurs"
			break
		end
		countdown(label, seconds)
	end
end
status.Value = ""
