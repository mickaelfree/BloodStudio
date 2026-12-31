local loaded, names = {}, {}
for _, module in ipairs(script.Parent.Services:GetDescendants()) do
	if module:IsA("ModuleScript") then
		local ok, service = pcall(require, module)
		if not ok then warn(service) continue end
		loaded[module.Name] = service
		table.insert(names, module.Name)
	end
end
table.sort(names)
for _, name in names do
	local service = loaded[name]
	if service.Start then task.spawn(service.Start, service, loaded) end
end
print("services", table.concat(names, ", "))
