-- Verrou de session : un joueur ne doit être chargé que par un serveur.
local store = game:GetService("DataStoreService"):GetDataStore("Verrous")
local JOB = "serveur-1"
local EXPIRE = 60 * 30

local function lock(id)
	local got = false
	local ok, err = pcall(function()
		store:UpdateAsync(tostring(id), function(current)
			if current and current.job ~= JOB and os.time() - current.at < EXPIRE then
				return
			end
			got = true
			return { job = JOB, at = os.time() }
		end)
	end)
	return ok and got, err
end

for try = 1, 5 do
	local ok, err = lock(42)
	print(try, ok, err)
	if ok then return end
	task.wait(1)
end
