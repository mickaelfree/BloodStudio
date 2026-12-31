for i = 1, 100 do
	task.spawn(function()
		local n = 0
		while task.wait() do n += 1 end
	end)
end
