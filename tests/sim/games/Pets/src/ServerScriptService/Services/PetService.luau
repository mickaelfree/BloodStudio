local ReplicatedStorage = game:GetService("ReplicatedStorage")
local RunService = game:GetService("RunService")
local Players = game:GetService("Players")
local Cleaner = require(ReplicatedStorage.Packages.Cleaner)

local Pet = {}
Pet.__index = Pet
Pet.__tostring = function(self) return `{self.kind} of {self.owner.Name}` end
function Pet.new(owner, kind)
	local self = setmetatable({ owner = owner, kind = kind, state = "follow", cleaner = Cleaner.new() }, Pet)
	self.model = self.cleaner:Add(ReplicatedStorage.Pets[kind]:Clone())
	self.model.Name = owner.Name .. kind
	self.model.PrimaryPart.Tag.Title.Text = owner.DisplayName .. "'s " .. kind
	self.model.Parent = workspace
	self.cleaner:Add(RunService.Heartbeat:Connect(function(dt) self:step(dt) end))
	self.cleaner:Add(task.spawn(function()
		while true do
			task.wait(2)
			self.state = if self.state == "follow" then "rest" else "follow"
		end
	end))
	return self
end
function Pet:step(dt)
	local character = self.owner.Character
	if self.state ~= "follow" or not character then return end
	local goal = character:GetPivot() * CFrame.new(3, 0, 3)
	self.model:PivotTo(self.model:GetPivot():Lerp(goal, math.min(dt * 10, 1)))
end

local PetService = { pets = {} }
function PetService:Start(services)
	local data = services.DataService
	local remote = Instance.new("RemoteFunction")
	remote.Name = "BuyPet"
	remote.Parent = ReplicatedStorage.Network
	local update = Instance.new("RemoteEvent")
	update.Name = "Update"
	update.Parent = ReplicatedStorage.Network
	data.Changed:Connect(function(player, key, value) update:FireClient(player, key, value) end)
	remote.OnServerInvoke = function(player, kind)
		local profile = data:Get(player)
		if type(kind) ~= "string" or not ReplicatedStorage.Pets:FindFirstChild(kind) then return false end
		if profile.coins < 60 then return false, "poor" end
		data:Set(player, "coins", profile.coins - 60)
		local pet = Pet.new(player, kind)
		self.pets[player] = self.pets[player] or {}
		table.insert(self.pets[player], pet)
		print("new", pet)
		return true, #self.pets[player]
	end
	Players.PlayerRemoving:Connect(function(player)
		for _, pet in self.pets[player] or {} do pet.cleaner:Clean() end
		self.pets[player] = nil
	end)
end
return PetService
