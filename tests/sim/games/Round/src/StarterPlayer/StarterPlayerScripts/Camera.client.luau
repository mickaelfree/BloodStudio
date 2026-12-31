local RunService = game:GetService("RunService")
local camera = workspace.CurrentCamera
local frames = 0
RunService:BindToRenderStep("Look", Enum.RenderPriority.Camera.Name, function(dt)
	frames += 1
	camera.CFrame = CFrame.lookAt(Vector3.new(0, 20, 20), Vector3.zero)
	if frames == 10 then
		print("camera runs", dt < 0.1)
		RunService:UnbindFromRenderStep("Look")
	end
end)
assert(_G.Kills == nil, "a client does not see the _G of the server")
