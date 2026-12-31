--!nonstrict
local Discounts = {}
local rules = {
	{ name = "vip", rate = 0.8, test = function(ctx) return ctx.vip end },
	{ name = "lot", rate = 0.9, test = function(ctx) return ctx.count >= 10 end },
	{ name = "fête", rate = 0.5, test = function(ctx) return ctx.day % 7 == 0 and not ctx.vip end },
}

function Discounts.price(base, ctx)
	local price, used = base * ctx.count, {}
	for _, rule in ipairs(rules) do
		if rule.test(ctx) then
			price *= rule.rate
			used[#used + 1] = rule.name
		end
	end
	return math.floor(price + 0.5), table.concat(used, "+")
end

function Discounts:add(name, rate, test)
	table.insert(rules, { name = name, rate = rate, test = test })
	return self
end

return Discounts
