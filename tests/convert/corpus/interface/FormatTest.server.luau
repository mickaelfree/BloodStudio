local Format = require(script.Parent.Format)
for _, n in { 0, 999, 1000, 1550, -2.5e6, 1e15, 7e18 } do print(Format.short(n), Format.commas(n)) end
print(Format.time(59), Format.time(61), Format.time(3725))
print(Format.bar(.42, 10), Format.bar(-1, 3), Format.bar(2, 3))
