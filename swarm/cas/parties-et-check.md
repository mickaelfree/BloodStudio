# Ce que de vrais jeux demandent encore à `reprise parties`, `play` et `check`

Des cas inventés, courts, trouvés en jouant de vrais jeux puis relancés par un deuxième agent, le 2 janvier 2027. Qui corrige un cas écrit son épreuve et retire le cas d'ici. Le texte des cas est en anglais.

### CAS 4 — One number without end (infinite or NaN), or too much memory, in one play loses the results of every play and names nothing
Case 1. src/ServerScriptService/Main.server.luau:
game.Players.PlayerAdded:Connect(function(player)
	if player.Name == "Leo" then
		local part = Instance.new("Part")
		part.Anchored = true
		part.Position = Vector3.new(0, math.huge, 0)
		part.Parent = workspace
	end
end)
play/a.play: join Mia / wait 1 / expect-seen server Players/Mia
play/b.play: join Leo / wait 1 / expect-seen server Players/Leo
Command: studio play .

Case 2, same message: part.Size = Vector3.new(math.huge, 1, 1), or Vector3.new(0/0, 1, 1).

Case 3:
local part = Instance.new("Part") part.Name = "Free" part.Position = Vector3.new(0, 5, 0) part.Parent = workspace
task.wait(3)
part.AssemblyLinearVelocity = Vector3.zero / 0
print("next line")
play: join Mia / wait 5 / expect-seen server Players/Mia

Case 4: as case 1, but for Leo: local heap = {} for i = 1, 12000000 do heap[i] = { i } end

CE QUE DIT LE STUDIO : Cases 1 and 2: {"ok":false,"error":"Luau runtime: Main:16459: expected finite Part fields"}. Case 3: Luau runtime: Main:9800: invalid argument #3 to 'clamp' (max must be greater than or equal to min). Case 4: Luau runtime: not enough memory.

Each time the good play a is lost as well, and no play, object or script line is named. A NaN position alone is handled (realm.astray).

In the version of 2 January: cases 1, 2 and 3 are not corrected. Case 4 is corrected only in part: play a is given, and b says "not enough memory" in its log. When the script fills the memory at start, it says 5 errors with an empty log. A received game of about 190 000 objects still loses its three plays there.

ROBLOX : A game does not stop for this: the script prints "next line" and only that part is lost or brought back to a limit.

REPAIR: send infinity to realm.astray like NaN; bring a size back between 0.001 and 2048; clean the speeds before solids.solve (the test in fall() comes too late); name the object in the last check (studio/native/luau.cpp:167). Above all, in studio/forge/garde.blood, answer_of: a play that stops must give its own failed result, not "fail" for the whole command.

Correction to the second report: each play already has its own process, so the memory is not used up by playing three together. The play with two players, where one leaves and returns, goes over 640 MiB alone; the two others pass alone in 10 s. Memory of a player who leaves is given back (13 visits tried).

CERTITUDE : Sure for the tool. Unsure of the exact place and size that Roblox gives.
POIDS : Took away every result of 2 of the 14 real games. It also turns any other small fault into "no answer".

### CAS 9 — The report of a play hides its errors: « @error and N more errors » alone, and a repeated warning pushes the others out
Case 1. src/ServerScriptService/Main.server.luau:
game.Players.PlayerAdded:Connect(function(player)
	for i = 1, 70 do player:SetAttribute("BerriesPickedInTheNorthernOrchard" .. i, 0) end
	print(player:FindFirstChild("Basket").Size)
end)
play/a.play:
join Ana
wait 1
expect-seen server Players/Ana @BerriesPickedInTheNorthernOrchard1 1
(the same line for 2 to 70)

Case 2. src/ServerScriptService/Main.server.luau:
local frame = Instance.new("Frame")
warn("the map is not loaded")
for i = 1, 300 do frame.Visible = nil end

Case 3. The same line `workspace.Nowhere:Destroy()` in three copies of a script.

Command: studio play . a

CE QUE DIT LE STUDIO : Case 1: "errors":1 and the log holds only "@error and 1 more errors". The real error (attempt to index nil with 'Size') is nowhere.
Case 2: only the line "warn: Frame "Frame".Visible received nil: the simulator reads it as false", again and again; "the map is not loaded" has disappeared. The same with 300 times warn("no sound").
Case 3: three lines for one cause.


ROBLOX : Does not apply to case 1. Studio's output window groups identical messages (case 2).

CAUSE: studio/sim/existing_play.blood, tell() (about line 1122): "the console keeps 3456 bytes", room = 3300; the checks are written first, and errors only while 1200 bytes are left. That limit is out of date for a game: studio/native/luau.cpp gives 256 KiB of log to a whole game (Limits whole), and 4 KiB only to the editor.

REPAIR: a larger room for a whole game, the first five different errors before the checks, identical warnings grouped with (x300) as errors already are, and the same error from copies of one script grouped.

CERTITUDE : Sure, run, and the cause read in the source.
POIDS : 2 real games showed 937 and 207 errors without one message, a third showed « and 8 more errors »; in a fourth, 29 log lines of 30 were the same warning and hid eight others. This is what hid most of the other faults of this list.

### CAS 10 — studio reprise parties: a name with a space and a text with two spaces make lines that can never pass
src/StarterPlayer/StarterPlayerScripts/Main.client.luau:
local gui = Instance.new("ScreenGui")
gui.Name = "Hud"
local box = Instance.new("Frame")
box.Name = "Left Side"
box.Size = UDim2.fromOffset(200, 50)
box.Parent = gui
local goal = Instance.new("TextLabel")
goal.Name = "Goal"
goal.Size = UDim2.fromOffset(200, 50)
goal.Text = "Team  0"
goal.Parent = box
local two = Instance.new("TextLabel")
two.Name = "Two"
two.Size = UDim2.fromOffset(200, 50)
two.Position = UDim2.fromOffset(0, 60)
two.Text = "Team  0"
two.Parent = gui
gui.Parent = game:GetService("Players").LocalPlayer:WaitForChild("PlayerGui")

Commands: studio reprise parties . --write ; studio play .
Or by hand: expect-text Mia Hud.Left Side.Goal Team  0 and expect-text Mia Hud.Two Team  0

CE QUE DIT LE STUDIO : text Hud.Left = Side.Goal Team 0 (not found) and text Hud.Two = Team 0 (found Team  0). The three plays are written, each with such a line, and reported failed. A backslash, quotes and %20 do not help: such an object cannot be named in a play.

ROBLOX : Does not apply: names and texts may hold spaces.

REPAIR: compare texts with their spaces reduced on both sides, and give a way to write a name with a space (quotes). In studio/rojo/firsts.blood, spoken() compares the line with its two spaces to a message with one, so the bad line is never taken away, and buttons() gives up on names with a space.

CERTITUDE : Sure, run.
POIDS : 2 of the 14 real games: 6 false failures in one, the only failed line of the other.

### CAS 11 — studio reprise parties writes « @ » before values kept in folders under the player: checks that always fail, or that vanish
src/ServerScriptService/Main.server.luau:
game.Players.PlayerAdded:Connect(function(player)
	local home = Instance.new("Folder") home.Name = "OrchardBasketsOfThePlayer" home.Parent = player
	for i = 1, 13 do
		local tree = Instance.new("Folder") tree.Name = "AppleTreeNumber" .. i tree.Parent = home
		local n = Instance.new("IntValue") n.Name = "ApplesStillOnTheTree" n.Value = i n.Parent = tree
	end
end)

Command: studio reprise parties .
Then with short names: a Folder "Bag" holding an IntValue "Apples" = 4.

CE QUE DIT LE STUDIO : It proposes expect-seen server Players/Mia @OrchardBasketsOfThePlayer/AppleTreeNumber1/ApplesStillOnTheTree 1 and 12 more, all failing. With the short names nothing is proposed: « this play checks nothing ».

ROBLOX : Does not apply. « @ » means an attribute. The right line is expect-seen server Players/Mia/Bag/Apples Value 4.

CAUSE: studio/replay/look.blood (Take.fill) puts attributes and value objects in the same list, and firsts.blood (expectation, scan, spoken) writes « @ » before both. prove() takes away a failing line only when the message was not cut at 90 characters, which is why long names stay.

CERTITUDE : Sure, run (the right form was run by the second person).
POIDS : 3 of the 14 real games: 61 false failures per play in two of them, 6 and 12 in the third. Every game that keeps its data in folders is concerned.

### CAS 12 — studio reprise parties writes plays that can only fail (« this play checks nothing »), and does not try what a script has made
1) src/StarterPlayer/StarterPlayerScripts/Main.client.luau:
game:GetService("UserInputService").InputBegan:Connect(function(input) if input.KeyCode == Enum.KeyCode.E then print("Mia fires") end end)

2) src/ServerScriptService/Main.server.luau:
local pad = Instance.new("Part")
pad.Name = "Pad"
pad.Anchored = true
pad.Size = Vector3.new(8, 1, 8)
pad.Position = Vector3.new(0, 0.6, 20)
pad.Parent = workspace
pad.Touched:Connect(function(hit)
	local who = game.Players:GetPlayerFromCharacter(hit.Parent)
	if who then who:SetAttribute("Won", true) end
end)

Command: studio reprise parties . --write

CE QUE DIT LE STUDIO : 1) boucle is good; arrivee and retour end with « wait 10 », are written, and fail: this play checks nothing. 2) "tried":0, and the three plays fail the same way.

ROBLOX : Does not apply.

REPAIR: with nothing to check, end with expect-seen server Players/Mia, which passes. And look for Touched on the parts that are in the world once the game has started: objects() in firsts.blood only searches the saved place.

CERTITUDE : Sure, run.
POIDS : 2 real games: 3 plays of 3 in one, 1 in the other, while the game has no error at arrival. The chests of that game, all made by a script, are never tried.

### CAS 13 — studio reprise parties gives nothing for a heavy game, and its advice is wrong
Any game whose single play takes about 10 s of real time. Not reduced to a few lines: it depends on the machine.
Command: studio reprise parties .

CE QUE DIT LE STUDIO : {"ok":false,"error":"ce programme n'a pas répondu (Operation timed out) : lancez make game-tools ..."} and no play is written. Source unchanged there.

ROBLOX : Does not apply.

CAUSE: studio/rojo/firsts.blood:41, ask() waits 120 s, and scan() gives all the tries to one single « studio play ». The reason given is always « lancez make game-tools ».

REPAIR: one call per try, keep what is already proved (at least the arrival play), and say that the game is heavy.

CERTITUDE : Sure for the reports (read for the 3 games) and for the source. I did not run the three games again.
POIDS : 3 of the 14 real games are left without any play, among them the ones with the most scripts.

### CAS 14 — In a play, the second of two screen objects with the same name cannot be named
src/StarterPlayer/StarterPlayerScripts/Main.client.luau:
local gui = Instance.new("ScreenGui")
gui.Name = "Hud"
for i, word in { "PLAY", "SHOP" } do
	local b = Instance.new("TextButton")
	b.Size = UDim2.fromOffset(200, 50)
	b.Position = UDim2.fromOffset(0, i * 60)
	b.Text = word
	b.Parent = gui
end
gui.Parent = game:GetService("Players").LocalPlayer:WaitForChild("PlayerGui")

play/a.play:
join Mia
wait 1
expect-text Mia Hud.TextButton PLAY
expect-text Mia Hud.TextButton[2] SHOP
click Mia Hud.TextButton[2]

Commands: studio play . a ; studio reprise parties .

CE QUE DIT LE STUDIO : text Hud.TextButton[2] = SHOP (not found), and @error click Mia: no button is named Hud.TextButton[2]. studio reprise parties proposes no check at all for this screen. Same in the version of 2 January. Yet studio/sim/README.md:102 documents touch Mia Workspace/Map/Door[2] for the world.

ROBLOX : Two children with the same name are allowed, and usual with Instance.new, which gives the class name.

CERTITUDE : Sure, run.
POIDS : 1 received game: 3 texts on its screen, none checked. Any interface made by a script without names.

### CAS 25 — « give » cannot give a value that expect-stat finds
src/ServerScriptService/Main.server.luau:
game.Players.PlayerAdded:Connect(function(player)
	local shown = Instance.new("Folder") shown.Name = "leaderstats" shown.Parent = player
	local score = Instance.new("IntValue") score.Name = "Shells" score.Parent = shown
	local purse = Instance.new("Folder") purse.Name = "Purse" purse.Parent = player
	local money = Instance.new("IntValue") money.Name = "Seashells" money.Parent = purse
	money.Changed:Connect(function(n) score.Value = n end)
end)

play/a.play:
join Ana
wait 1
expect-stat Ana Seashells 0
give Ana Seashells 50
wait 1
expect-stat Ana Shells 50

Command: studio play . a

CE QUE DIT LE STUDIO : stat Seashells = 0 (found 0) passes, then @error give Ana: Ana has no money and no score named Seashells.

ROBLOX : Does not apply. REPAIR: give searches where expect-stat searches, and accepts a path (Purse/Seashells).

CERTITUDE : Sure, run.
POIDS : 2 real games: no play can buy anything, so the heart of the game is never tried.

### CAS 16 — studio check says ok when a require names a module that does not exist, or with the wrong capital letter
src/ReplicatedStorage/Shared/settings.luau: return { speed = 20 }
src/ServerScriptService/Main.server.luau:
local Settings = require(game:GetService("ReplicatedStorage").Shared.Settings)
print(Settings.speed)

Variants:
- local Shared = game:GetService("ReplicatedStorage"):WaitForChild("Shared") then require(Shared.Settings)
- require(script.Tools) when the child is called tools

Commands: studio check . ; studio play . a

CE QUE DIT LE STUDIO : check: ok true, "issues":[], no trap, for the three forms. play: @error Settings is not a member of Folder "Shared", did you mean settings? For require(script.Parent.tools), when the module is Tools, check does refuse: « n'existe pas, et ce script s'arrête là ».

ROBLOX : Names keep their capitals: the script stops there with "Settings is not a valid member of Folder".

REPAIR: use the test of script.Parent.X for a service followed by folders, for WaitForChild("text") and for script.X, and give the right path when the module exists with other capitals or one level lower.

CERTITUDE : Sure: play and check of the same tool contradict each other.
POIDS : 1 received game: 14 more requires of this kind are missed, and check says ok while the server still stops.

### CAS 18 — studio check announces as mistakes lines that are right: type asked before use, setmetatable after the table, Spawn, Delay and Wait
1) src/ReplicatedStorage/Lamp.luau:
local Lamp = {}
function Lamp.Light(size) return size * 2 end
return Lamp
src/ServerScriptService/Main.server.luau:
local Lamp = require(game.ReplicatedStorage.Lamp)
if type(Lamp.Glow) == "function" then Lamp.Glow(3) end
if typeof(Lamp.Colours) == "table" then print(Lamp.Colours[1]) end
if Lamp.Shade then Lamp.Shade(1) end

2) src/ServerStorage/Shelf.luau:
local Shelf = {}
Shelf.__index = Shelf
function Shelf:Take(name) return name end
local Library = {}
function Library.Open(name)
	local shelf
	shelf = { Name = name, Copy = { Take = function(_, n) return shelf:Take(n) end } }
	setmetatable(shelf, Shelf)
	return shelf
end
return Library
src/ServerScriptService/Main.server.luau:
local shelf = require(game.ServerStorage.Shelf).Open("Novels")
print(shelf:Take("Moby"))

3) Spawn(function() print("a") end) Delay(0.1, function() print("b") end) Wait(0.1)
print(pcall(function() return ElapsedTime() end)) print(pcall(function() return Version() end)) print(pcall(function() return stats() end))

Commands: studio check . ; studio play . a

CE QUE DIT LE STUDIO : 1) Lamp n'a pas « Glow », qu'aucun script n'écrit : il vaut toujours nil, and the same for Colours; Shade is rightly left alone. 2) shelf n'a pas de fonction « Take » : Name ? while the play prints Moby. 3) « Spawn » n'est déclaré nulle part : spawn ? and the same for Delay, Wait, ElapsedTime, Version and Stats, while the play prints a and b. The play itself refuses ElapsedTime, Version, version, Stats, stats and printidentity.

ROBLOX : 1) Nothing wrong happens, the branch is not taken. 2) Prints Moby. 3) Spawn, Delay and Wait are old global functions that still work: the right words are « déconseillé : task.spawn », not « n'est déclaré nulle part ».

REPAIR (studio/lsp/errors.blood): asked_first must also know type(X) == and typeof(X) ==; follow setmetatable after the assignment; put the capitalised old names beside spawn, delay and wait.

CERTITUDE : Sure for 1, 2 and Spawn, Delay, Wait: the play of the same tool shows it. Almost sure for ElapsedTime, Version and Stats.
POIDS : 3 of the 14 real games. In two of them about 7 false lines hide the one true trap, and the setmetatable alarm is on a public save library used by many games.

### CAS 19 — studio check writes the key « traps » twice: a program that reads the JSON loses the streaming trap
A place with Workspace.StreamingEnabled = true, a SpawnLocation at 0, 0, 0 and an anchored Part « Well » at 400, 5, 0.
src/StarterPlayer/StarterPlayerScripts/F.client.luau:
print(workspace.Well.Position)
print(Color3.new(200, 100, 50))

Commands: studio import place.rbxlx JEU ; studio check JEU

CE QUE DIT LE STUDIO : ..."traps":[{... Workspace.Well est à 398 studs du départ ...}],"traps":[{... Color3.new attend des nombres de 0 à 1 ...}],"issues":[]. studio build writes only the first list, and so says nothing of Color3.new.

ROBLOX : Does not apply.

PLACES: studio/forge/roblox.blood:362 writes one list and :373 another. Put both in one.

CERTITUDE : Sure, run.
POIDS : 1 received game: its first trap, a part that is not there yet, is never seen by a program.

### CAS 20 — studio check misses a wrong Player member when the RemoteEvent comes from the saved tree
Rojo project:
server/Ping.model.json: { "className": "RemoteEvent" }
server/Main.server.luau:
script.Parent.Ping.OnServerEvent:Connect(function(player)
	print(player.character)
end)

Commands: studio import PROJET JEU ; studio check JEU ; studio api check JEU

CE QUE DIT LE STUDIO : ok true, no trap; api check finds no fault either. When the script makes the event itself with Instance.new("RemoteEvent"), check says: « character » n'existe pas (Player) : Character ?

ROBLOX : The first argument of OnServerEvent is always the Player, wherever the event comes from, and player.character stops the script. REPAIR: the name of the event is enough, OnServerEvent belongs to one class only (OnServerInvoke = function(player) as well).

CERTITUDE : Sure, both run.
POIDS : 1 received game: the only script error of that game is missed.
