-- Chaque étape transforme les données d'une version à la suivante.
local Migrations = {
	[1] = function(d) d.Coins = d.Money or 0; d.Money = nil return d end,
	[2] = function(d)
		d.Inventory = {}
		for _, id in d.Items or {} do
			d.Inventory[id] = (d.Inventory[id] or 0) + 1
		end
		d.Items = nil
		return d
	end;
	[3] = function(d)
		d.Settings = { ["music volume"] = .5, ["end"] = false, sfx = 1. }
		return d
	end,
}

local M = {}
M.latest = #Migrations + 1

function M.run(data)
	local version = data.Version or 1
	while version < M.latest do
		data = assert(Migrations[version], "pas d'étape " .. version)(data)
		version += 1
		data.Version = version
	end
	return data, version
end

return M
