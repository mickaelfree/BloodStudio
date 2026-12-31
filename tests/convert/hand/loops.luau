local t = { a = 1 }
for k, v in t do print(k, v) end
for k, v in next, t do print(k, v) end
for k, v in pairs(t) do print(k, v) end
for x in t do print(x) end
local i = 0
while i < 3 do i += 1 end
repeat
	local done = i > 5
	i += 1
until done
do local i = 1 print(i) end
if i == 1 then print("un") elseif i == 2 then print("deux") else print("autre") end
print(if i > 1 then "plusieurs" elseif i == 1 then "un" else "zéro")
