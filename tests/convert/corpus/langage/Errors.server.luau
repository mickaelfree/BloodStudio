local function risky(n)
	if n == 1 then error("texte") end
	if n == 2 then error({ code = 404 }) end
	if n == 3 then error("sans position", 0) end
	if n == 4 then local x = nil; return x.y end
	if n == 5 then return #nil end
	return n
end
for n = 1, 6 do
	local ok, e = pcall(risky, n)
	print(n, ok, type(e) == "table" and e.code or e)
end
print(xpcall(risky, function(e) return "géré : " .. tostring(e) end, 1))
print(select(2, pcall(assert, false, "message")), select("#", pcall(assert, 1, 2, 3)))
print(pcall(pcall, error, "x"))
assert(true); error("dernière erreur")
