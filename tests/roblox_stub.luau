-- Minimal offline stand-in for the Roblox APIs used by Coin Rush.
local methods = {}
function methods:GetService(name)
    return self[name]
end
function methods:WaitForChild(name)
    return self:FindFirstChild(name)
end
function methods:FindFirstChild(name)
    for _, child in self._children do
        if child.Name == name then return child end
    end
    return nil
end
function methods:FindFirstChildOfClass(className)
    for _, child in self._children do
        if child.ClassName == className then return child end
    end
    return nil
end
function methods:GetChildren()
    return table.clone(self._children)
end
function methods:Destroy()
    self.Parent = nil
end

local function signal()
    local listeners = {}
    return {
        Connect = function(_, callback)
            table.insert(listeners, callback)
            return { Disconnect = function() end }
        end,
        Fire = function(_, ...)
            for _, callback in listeners do callback(...) end
        end,
    }
end

local function instance(className, name)
    local item = {
        ClassName = className,
        Name = name or className,
        Parent = nil,
        _children = {},
        Anchored = false,
        CanCollide = true,
        Touched = signal(),
    }
    setmetatable(item, {
        __index = function(self, key)
            if methods[key] then return methods[key] end
            return rawget(self, key)
        end,
        __newindex = function(self, key, value)
            if key == "Parent" and value ~= nil then
                table.insert(value._children, self)
            end
            rawset(self, key, value)
        end,
    })
    return item
end

game = instance("DataModel", "Game")
workspace = instance("Workspace", "Workspace")
game.Workspace = workspace
game.ReplicatedStorage = instance("ReplicatedStorage", "ReplicatedStorage")
game.Players = instance("Players", "Players")
game.Players.PlayerAdded = signal()
game.Players.GetPlayers = function() return {} end
game.RunService = instance("RunService", "RunService")
game.TweenService = instance("TweenService", "TweenService")
game.ServerStorage = instance("ServerStorage", "ServerStorage")

Vector3 = {
    new = function(x, y, z) return { X = x or 0, Y = y or 0, Z = z or 0 } end,
    zero = { X = 0, Y = 0, Z = 0 },
    one = { X = 1, Y = 1, Z = 1 },
}
Color3 = {
    fromRGB = function(r, g, b) return { R = r / 255, G = g / 255, B = b / 255 } end,
    new = function(r, g, b) return { R = r or 0, G = g or 0, B = b or 0 } end,
}
CFrame = { new = function() return { Position = Vector3.zero } end }
Instance = { new = function(className) return instance(className) end }
TweenInfo = { new = function() return {} end }
task = { wait = function() return 0 end, spawn = function(fn) fn() end, defer = function(fn) fn() end }

-- ModuleScripts resolve through ReplicatedStorage for this stub.
local modules = {}
function __bs_register(name, value)
    modules[name] = value
    local folder = game.ReplicatedStorage
    local marker = instance("ModuleScript", name)
    marker.Parent = folder
end
function __bs_require(name)
    return modules[name]
end
