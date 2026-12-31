local Discounts = require(script.Parent.Discounts)
Discounts:add("nuit", 0.95, function(c) return c.hour ~= nil and c.hour > 20 end):add("rien", 1, function() return true end)
for day = 6, 8 do
	for _, vip in { true, false } do
		print(day, vip, Discounts.price(19, { count = day, vip = vip, day = day, hour = day * 3 }))
	end
end
print((Discounts.price(1, { count = 10, day = 1 })))
