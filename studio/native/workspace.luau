-- SPDX-License-Identifier: GPL-3.0-only
-- Minimal offline Play bindings. No access to files, accounts or live services.
local send = __bs_update
__bs_update = nil
local children = {}
local vector = {}
vector.__index = vector
local function vec(x, y, z)
    return table.freeze(setmetatable({ X = x or 0, Y = y or 0, Z = z or 0 }, vector))
end
function vector.__add(a, b) return vec(a.X+b.X, a.Y+b.Y, a.Z+b.Z) end
function vector.__sub(a, b) return vec(a.X-b.X, a.Y-b.Y, a.Z-b.Z) end
function vector.__mul(a, b)
    if type(a) == "number" then a, b = b, a end
    return vec(a.X*b, a.Y*b, a.Z*b)
end
function vector.__tostring(a) return string.format("%g, %g, %g", a.X, a.Y, a.Z) end
Vector3 = table.freeze({ new = vec, zero = vec(), one = vec(1,1,1) })
local function rgb(r,g,b)
    return table.freeze({R = math.clamp(r,0,1), G = math.clamp(g,0,1), B = math.clamp(b,0,1)})
end
Color3 = table.freeze({ new = rgb, fromRGB = function(r,g,b) return rgb(r/255,g/255,b/255) end })
workspace = { Name = "Workspace", ClassName = "Workspace" }
function workspace:GetChildren() return table.clone(children) end
function workspace:FindFirstChild(name)
    for _, item in children do
        if item.Name == name then return item end
    end
    return nil
end
setmetatable(workspace, {__index = workspace.FindFirstChild})
game = { Workspace = workspace }
function game:GetService(name)
    if name == "Workspace" then return workspace end
    error("Unimplemented service " .. name, 2)
end
local function channel(value) return math.round(math.clamp(value,0,1) * 255) end
local function addPart(id,name,x,y,z,w,h,d,r,g,b,className)
    className = className or "Part"
    assert(className == "Part" or className == "SpawnLocation" or className == "Seat")
    local data = {Name=name, Position=vec(x,y,z), Size=vec(w,h,d), Color=Color3.fromRGB(r,g,b),
                  ClassName=className, Anchored=true, Parent=workspace}
    -- Match the supported XML profiles. Only Position, Size and Color can
    -- be changed in the local Play copy. There is no Humanoid simulation.
    if className == "SpawnLocation" then
        data.Enabled, data.Neutral = true, true
    elseif className == "Seat" then
        data.Disabled = false
    end
    function data:IsA(kind)
        return kind == className or kind == "Part" or kind == "FormFactorPart" or
               kind == "BasePart" or kind == "PVInstance" or kind == "Instance" or kind == "Object"
    end
    local item = setmetatable({}, {
        __index = data,
        __metatable = "locked",
        __newindex = function(_, key, value)
            if key ~= "Position" and key ~= "Size" and key ~= "Color" then
                error("Unsupported Part property " .. tostring(key), 2)
            end
            data[key] = value
            local p, s, c = data.Position, data.Size, data.Color
            send(id,p.X,p.Y,p.Z,s.X,s.Y,s.Z,channel(c.R),channel(c.G),channel(c.B))
        end
    })
    table.insert(children,item)
end
