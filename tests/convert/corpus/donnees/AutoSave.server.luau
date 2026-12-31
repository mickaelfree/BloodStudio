local Players = game:GetService("Players")
local DataManager = require(script.Parent.DataManager)
local INTERVAL = 7

while true do
	task.wait(INTERVAL)
	for i, player in Players:GetPlayers() do
		if not DataManager.get(player) then continue end
		local ok, err = pcall(DataManager.save, player)
		if ok then print(("[%d] sauvegarde de %s"):format(i, player.Name)) else warn(err) end
	end
	if os.clock() > 25 then break end
end
print "fin des sauvegardes"
