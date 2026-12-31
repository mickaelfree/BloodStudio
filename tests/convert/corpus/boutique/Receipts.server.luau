-- Achats en Robux : ne donner qu'une fois, même si l'appel revient.
local MarketplaceService = game:GetService("MarketplaceService")
local Players = game:GetService("Players")
local done = {}

local products = {
	[1] = function(player) player:SetAttribute("Gems", (player:GetAttribute("Gems") or 0) + 100) return true end,
	[2] = function(player)
		player:SetAttribute("VIP", true)
		return true
	end,
}

MarketplaceService.ProcessReceipt = function(info)
	local key = info.PlayerId .. "_" .. info.PurchaseId
	if done[key] then return Enum.ProductPurchaseDecision.PurchaseGranted end
	local player
	for _, p in Players:GetPlayers() do
		if p.UserId == info.PlayerId then player = p break end
	end
	if not player then return Enum.ProductPurchaseDecision.NotProcessedYet end
	local handler = products[info.ProductId]
	local ok, result = pcall(handler, player)
	if not ok or not result then
		warn("achat " .. key, result)
		return Enum.ProductPurchaseDecision.NotProcessedYet
	end
	done[key] = true
	return Enum.ProductPurchaseDecision.PurchaseGranted
end
