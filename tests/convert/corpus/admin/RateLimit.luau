-- Seau à jetons
local RateLimit = {}
function RateLimit.new(rate: number, burst: number)
	local buckets = {}
	return function(who, cost: number?): boolean
		local now = os.clock()
		local b = buckets[who]
		if not b then b = { tokens = burst, at = now } buckets[who] = b end
		b.tokens = math.min(burst, b.tokens + (now - b.at) * rate)
		b.at = now
		if b.tokens < (cost or 1) then return false end
		b.tokens -= cost or 1
		return true
	end, buckets
end
return RateLimit
