local Format = {}
local SUFFIXES = { "", "K", "M", "B", "T" }

function Format.short(n: number): string
	local neg = n < 0
	if neg then n = -n end
	local i = 1
	while n >= 1000 and i < #SUFFIXES do n /= 1000; i += 1 end
	local text = if i == 1 then tostring(n) else string.format("%.1f", n):gsub("%.0$", "")
	return (neg and "-" or "") .. text .. SUFFIXES[i]
end

function Format.time(s: number)
	local h, m = s // 3600, s % 3600 // 60
	return if h > 0 then ("%d:%02d:%02d"):format(h, m, s % 60) else ("%02d:%02d"):format(m, s % 60)
end

function Format.commas(n)
	local s = tostring(math.floor(n)):reverse():gsub("(%d%d%d)", "%1 ")
	return (s:reverse():gsub("^ ", ""))
end

function Format.bar(ratio, width)
	local full = math.floor(math.clamp(ratio, 0, 1) * width + .5)
	return ("█"):rep(full) .. ("░"):rep(width - full)
end

return Format
