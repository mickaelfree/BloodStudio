local HttpService = game:GetService("HttpService")
local LEVELS = { debug = 1, info = 2, warn = 3, error = 4 }
local Logger = { level = LEVELS.info, sinks = {} }

for name, value in LEVELS do
	Logger[name] = function(fmt, ...)
		if value < Logger.level then return end
		local ok, text = pcall(string.format, fmt, ...)
		if not ok then text = fmt .. " (" .. select("#", ...) .. " arguments)" end
		for _, sink in Logger.sinks do sink(name:upper(), text) end
	end
end

table.insert(Logger.sinks, print)
table.insert(Logger.sinks, function(level, text)
	if level == "ERROR" then print(HttpService:JSONEncode({ content = `**{level}** {text}` })) end
end)
Logger.debug("caché %d", 1)
Logger.info("%s a rejoint", "Ana")
Logger.warn("mauvais %d", "format")
Logger.error("cassé : %s", nil)
