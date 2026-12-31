local allow, buckets = require(script.Parent.RateLimit).new(2, 3)
local out = {}
for i = 1, 12 do
	table.insert(out, if allow("ana", i == 6 and 2 or nil) then "x" else ".")
	task.wait(.2)
end
print(table.concat(out), math.floor(buckets.ana.tokens * 10))
