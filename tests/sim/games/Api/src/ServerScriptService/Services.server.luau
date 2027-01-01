local HttpService = game:GetService("HttpService")
local text = HttpService:JSONEncode({ b = { 1, 2.5, "q\"\n" }, a = true })
assert(text == [[{"a":true,"b":[1,2.5,"q\"\n"]}]], text)
local back = HttpService:JSONDecode(' { "x" : [ 1e3 , -2, null ], "y": {"z": "\\u00e9\\ud83d\\ude00"} } ')
assert(back.x[1] == 1000 and back.x[2] == -2 and back.y.z == "é😀")
assert(not pcall(HttpService.JSONDecode, HttpService, "{") and not pcall(HttpService.GetAsync, HttpService, "http://example.com"))
assert(HttpService:GenerateGUID(false) ~= HttpService:GenerateGUID(false) and #HttpService:GenerateGUID() == 38)

local scores = game:GetService("DataStoreService"):GetOrderedDataStore("Top")
for name, score in { a = 3, b = 9, c = 5 } do scores:SetAsync(name, score) end
local page = scores:GetSortedAsync(false, 2)
local rows = page:GetCurrentPage()
assert(#rows == 2 and rows[1].key == "b" and rows[2].value == 5 and not page.IsFinished)
page:AdvanceToNextPageAsync()
assert(page:GetCurrentPage()[1].key == "a" and page.IsFinished)
local store = game:GetService("DataStoreService"):GetDataStore("Bag")
local bag = { gold = 1 }
store:SetAsync("k", bag)
bag.gold = 99
assert(store:GetAsync("k").gold == 1 and store:IncrementAsync("n", 4) == 4 and store:GetAsync("none") == nil)
assert(store:UpdateAsync("k", function(old) old.gold += 1 return old end).gold == 2)
assert(not pcall(store.SetAsync, store, "bad", { part = workspace }))

local Lighting = game:GetService("Lighting")
assert(Lighting.ClockTime == 6.5 and Lighting.TimeOfDay == "06:30:00" and Lighting:GetMinutesAfterMidnight() == 390)
Lighting.TimeOfDay = "18:15:00"
assert(Lighting.ClockTime == 18.25)
local path = game:GetService("PathfindingService"):CreatePath({ AgentRadius = 2 })
path:ComputeAsync(Vector3.zero, Vector3.new(16, 0, 0))
local points = path:GetWaypoints()
assert(path.Status == Enum.PathStatus.Success and #points == 5 and points[5].Position.X == 16)
assert(os.date("!%Y-%m-%d %H:%M", 951782400) == "2000-02-29 00:00" and os.time({ year = 2000, month = 2, day = 29, hour = 0 }) == 951782400)
assert(os.date("!*t", 951868800).yday == 61 and os.date("!%A", 0) == "Thursday")
assert(game:GetService("RunService"):IsServer() and game.Workspace == workspace and game:IsLoaded())
assert(not pcall(function() return game:GetService("NoSuchService") end))

local ask = Instance.new("BindableFunction")
ask.OnInvoke = function(n) task.wait(0.1) return n * 2, "ok" end
local double, word = ask:Invoke(21)
assert(double == 42 and word == "ok")
local bell = Instance.new("BindableEvent")
task.delay(0.1, function() bell:Fire("ding", 1) end)
local sound, times = bell.Event:Wait()
assert(sound == "ding" and times == 1)

-- A player without a team has nil, and a team counts only its players.
local red = Instance.new("Team")
red.AutoAssignable = false
red.Parent = game:GetService("Teams")
local who = game:GetService("Players"):GetPlayers()[1] or game:GetService("Players").PlayerAdded:Wait()
assert(who.Team == nil and #red:GetPlayers() == 0)
who.Team = red
assert(who.Team == red and #red:GetPlayers() == 1)
who.Team = nil
assert(who.Team == nil and #red:GetPlayers() == 0)

-- A body that turns two hundred times stays where it is put, and keeps its shape.
local body = who.Character or who.CharacterAdded:Wait()
local root, head = body:WaitForChild("HumanoidRootPart"), body:WaitForChild("Head")
local far = (head.Position - root.Position).Magnitude
for i = 1, 200 do
	local at = Vector3.new(i % 7, 5, -i % 5)
	root.CFrame = CFrame.lookAt(at, at + Vector3.new(math.sin(i), 0, math.cos(i)))
end
assert((root.Position - Vector3.new(200 % 7, 5, -200 % 5)).Magnitude < 0.001, tostring(root.Position))
assert(math.abs((head.Position - root.Position).Magnitude - far) < 0.01, tostring(head.Position))
print("services fine")
