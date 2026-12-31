local MarketplaceService = game:GetService("MarketplaceService")
local BadgeService = game:GetService("BadgeService")
local Players = game:GetService("Players")
local CASH, DOUBLE = 501, 777

MarketplaceService.ProcessReceipt = function(receipt)
	local player = Players:GetPlayerByUserId(receipt.PlayerId)
	if not player then
		return Enum.ProductPurchaseDecision.NotProcessedYet
	end
	if receipt.ProductId == CASH then
		player.leaderstats.Cash.Value += 1000
		if not BadgeService:UserHasBadgeAsync(player.UserId, 9) then
			BadgeService:AwardBadge(player.UserId, 9)
		end
	end
	return Enum.ProductPurchaseDecision.PurchaseGranted
end

Players.PlayerAdded:Connect(function(player)
	print("double", MarketplaceService:UserOwnsGamePassAsync(player.UserId, DOUBLE))
	player.Chatted:Connect(function(message)
		if string.lower(message) == "/shop" then
			MarketplaceService:PromptGamePassPurchase(player, DOUBLE)
		end
	end)
end)
MarketplaceService.PromptGamePassPurchaseFinished:Connect(function(player, pass, bought)
	print(player.Name, pass, bought and "bought" or "refused")
end)
