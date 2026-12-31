local Weather = require(script.Parent.Weather)
local stop = Weather.onChange(function(new, old) print(old .. " → " .. new) end)
local n = 0
for pick = 1, 6 do if Weather.step(pick % 2 + 1) then n += 1 end end
stop()
print(n, Weather.step(1), Weather.current, #Weather.listeners)
