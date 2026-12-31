local angle = 0
while true do
	angle += wait() * 2
	script.Parent.Orientation = Vector3.new(0, math.deg(angle) % 360, 0)
end
