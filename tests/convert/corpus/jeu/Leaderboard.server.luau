local store = game:GetService("DataStoreService"):GetOrderedDataStore("Scores")
local scores = { { "Ana", 120 }, { "Bob", 340 }, { "Chloé", 340 }, { "Dany", 5 } }
table.sort(scores, function(a, b) return a[2] > b[2] or (a[2] == b[2] and a[1] < b[1]) end)

local lines, rank, previous = {}, 0, nil
for i, entry in scores do
	local name, score = entry[1], entry[2]
	if score ~= previous then rank, previous = i, score end
	lines[i] = string.format("%2d. %-8s %5d", rank, name, score)
	local ok = pcall(store.SetAsync, store, name, score)
	if not ok then lines[i] ..= " (non sauvé)" end
end
print("\n" .. table.concat(lines, "\n"))
