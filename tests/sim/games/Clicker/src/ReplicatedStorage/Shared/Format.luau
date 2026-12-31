local names = { "", "K", "M", "B" }
return function(n: number): string
	local i = 1
	while n >= 1000 and i < #names do
		n /= 1000
		i += 1
	end
	return if i == 1 then tostring(n) else string.format("%.1f%s", n, names[i])
end
