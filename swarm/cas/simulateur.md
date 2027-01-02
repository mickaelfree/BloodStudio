# Ce que de vrais jeux demandent encore au simulateur

Des cas inventés, courts, trouvés en jouant de vrais jeux puis relancés par un deuxième agent, le 2 janvier 2027. Qui corrige un cas écrit son épreuve et retire le cas d'ici. Le texte des cas est en anglais.

### CAS 2 — A member or a service that Roblox has and the simulator lacks stops the whole script, with a message that says it does not exist
One script each, in src/StarterPlayer/StarterPlayerScripts or src/ServerScriptService:
1. local f = Instance.new("ScrollingFrame") f.TopImage = f.MidImage print("the rest")
2. print(Instance.new("UIListLayout").VerticalFlex)
3. print(Instance.new("HumanoidDescription").HatAccessory)
4. print(workspace:PGSIsEnabled())
5. print(workspace.FilteringEnabled)
6. print(game:GetService("UserInputService"):GetImageForKeyCode(Enum.KeyCode.ButtonX))
7. print(game:GetService("GamepadService").GamepadCursorEnabled)
8. game:GetService("MarketplaceService").PromptBulkPurchaseFinished:Connect(function() end)
9. print(game:GetService("KeyframeSequenceProvider"):RegisterKeyframeSequence(Instance.new("KeyframeSequence")))
10. print(game:GetService("ContentProvider"):GetAssetFetchStatus("rbxassetid://1"))
11. print(game:GetService("UserService"))
12. print(game:GetService("AssetService"):CreateEditableMesh())

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Commands: studio play . a ; studio check . ; studio api check . ; studio api show ScrollingFrame.MidImage ; studio api show Workspace.FilteringEnabled

CE QUE DIT LE STUDIO : play: one "@error ... MidImage is not a member of ScrollingFrame \"ScrollingFrame\" in the simulator" per script (11: the service "UserService" is not in the simulator), and the rest of the script never runs.

studio check: ok true, nothing said. studio api check does know: "MidImage marche chez Roblox, et studio play ne le connaît pas". api show even gives the default, rbxasset://textures/ui/Scroll/scroll-middle.png. But api show says "played":"oui" for Workspace.FilteringEnabled and Humanoid.PlayEmote, which the play refuses.



ROBLOX : All are in references/api.txt: 4053 MidImage, 5676 PGSIsEnabled, 5627 FilteringEnabled, 5380 GetImageForKeyCode, 1959 GamepadCursorEnabled, 2933 PromptBulkPurchaseFinished, 2763 RegisterKeyframeSequence, 1293 GetAssetFetchStatus, 5423 UserService, 224 CreateEditableMesh. Roblox returns the default value and the script goes on. Online, CreateEditableMesh can still fail if the experience has no permission.

REPAIR, one for all: when a property unknown to the simulator is in the table of studio api (studio/api/defaults.blood, about 1730 values), give that default and warn once. For a method or an event, say "Roblox has it, the simulator does not play it" instead of "is not a member". Make studio check repeat what api check calls "unplayed".

Used by several real games and refused: GetImageForKeyCode; TopImage, BottomImage and MidImage; VerticalScrollBarPosition, HorizontalScrollBarInset, VerticalScrollBarInset; DominantAxis and AspectType of UIAspectRatioConstraint; GamepadCursorEnabled and DisableGamepadCursor; ClipToDeviceSafeArea; HorizontalFlex, VerticalFlex, ItemLineAlignment; Attachment.Axis; SurfaceGui.ZOffset and MaxDistance; DataStore:GetVersionAsync and ListVersionsAsync; the fields of HumanoidDescription; BadgeService:AwardBadgeAsync; Humanoid:PlayEmote; TextService:GetTextBoundsAsync.

CERTITUDE : Sure that they exist and that the play refuses them. I read every open, non-deprecated property of the classes the simulator can make: 734 answer, 466 are refused, and 86 classes that Roblox can make cannot be made. references/api-etat.txt already counts 1430 absent members.
POIDS : Seen in at least 7 of the 14 real games. Each one stops a whole script (menu, leaderboard, car, chat). GetImageForKeyCode is in 5 games, the scroll bar images in 4.

### CAS 3 — The scripts and settings that Roblox puts in by itself are missing: PlayerModule, Animate, Health, and the children of TextChatService
src/StarterPlayer/StarterPlayerScripts/Main.client.luau:
local me = game.Players.LocalPlayer
print("module", me:WaitForChild("PlayerScripts"):WaitForChild("PlayerModule", 3))
local body = me.Character or me.CharacterAdded:Wait()
print("animate", body:WaitForChild("Animate", 3))
print("health", body:FindFirstChild("Health"))
print("bar", game:GetService("TextChatService"):FindFirstChildOfClass("ChatInputBarConfiguration"))

play/a.play: join Mia / wait 8 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : module nil, animate nil, health nil, bar nil (the last one tried in a server script of a place without TextChatService). Without the time limit the script waits for ever, with only an "Infinite yield possible" warning.

ROBLOX : PlayerModule, Animate and ChatInputBarConfiguration are there unless the game replaces them; PlayerModule gives GetControls and GetCameras when required. Health, the script that gives life back, is there too.

REPAIR: put them in. If not, say at once "Roblox puts PlayerModule there by itself, the simulator does not have it", rather than the general warning.

CERTITUDE : Sure for PlayerModule, Animate and Health (default content of every player). Nearly sure for the chat objects.
POIDS : In one game four client scripts wait for ever on their first lines: the whole interface is dead in the simulator with 0 errors, so the report looks clean. 3 other games use PlayerModule or Animate in a less blocking way, or Animate only.

### CAS 5 — A part of density 0 has mass 0 and its position becomes NaN, without any error
src/ServerScriptService/Main.server.luau:
local floor = Instance.new("Part") floor.Anchored = true floor.Size = Vector3.new(50, 1, 50) floor.Parent = workspace
local p = Instance.new("Part") p.Name = "Foam" p.Position = Vector3.new(0, 9, 0)
p.CustomPhysicalProperties = PhysicalProperties.new(0, 0.3, 0.5) p.Parent = workspace
print("mass", p:GetMass(), p.CustomPhysicalProperties.Density)
task.wait(1) print("foam", p.Position)

play/a.play: join Ana / wait 2 / expect-seen server Players/Ana
Command: studio play . a

CE QUE DIT LE STUDIO : mass 0 0, then foam -nan, -nan, -nan, and the play is ok with 0 errors.

ROBLOX : Density is raised to a small minimum, so the part is very light, falls and lies on the floor.

REPAIR: a minimum (and a maximum of 100) in PhysicalProperties.new, studio/sim/existing_types.blood:581. Friction and elasticity have limits too.

CERTITUDE : Sure that no part becomes NaN in Roblox for this. The exact minimum (0.01 or 0.0001) has to be read in Roblox Studio: print(PhysicalProperties.new(0, 0.3, 0.5).Density).
POIDS : 1 received game, on every car. Once its other errors are worked around, it stops all its plays (through the case above).

### CAS 6 — An object named by a number is not found: FindFirstChild(2), WaitForChild(2), folder[2], HasTag("4") after AddTag(4)
src/ServerScriptService/Main.server.luau:
local folder = Instance.new("Folder")
folder.Name = "Gates"
folder.Parent = workspace
local gate = Instance.new("Part")
gate.Name = "2"
gate.Anchored = true
gate.Parent = folder
print("find", folder:FindFirstChild(2), "text", folder:FindFirstChild("2"))
print("wait", folder:WaitForChild(2, 1))
print("index", pcall(function() return folder[2] end))
folder:AddTag(4)
print("tag", folder:HasTag("4"))

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : find nil text 2 / wait nil / index false ... 2 is not a member of Folder "Gates" in the simulator / tag false. Without a time limit: Infinite yield possible on Workspace.Gates:WaitForChild("2"), although the child "2" is there.

The simulator already turns the number into text for Name = 7, Text = 5, SetAttribute(5, ...) and the key of a DataStore.

ROBLOX : These arguments are texts and Roblox turns a number into text, as studio/api/README.md says itself: find 2, wait 2, tag true. `folder:WaitForChild(level.Value)` is usual in obby games.

REPAIR: one conversion at the door of child() and of the tag methods.

CERTITUDE : Sure for the methods, from the rule on text arguments (not tried in Roblox). Fairly sure for folder[2].
POIDS : 2 of the 14 real games: a player never put back on their checkpoint while the play stays green, and a race that stops when the cars are placed. The same kind of call is in about 4 games.

### CAS 7 — game["Run Service"] is refused by the play and by studio check
src/StarterPlayer/StarterPlayerScripts/Main.client.luau:
game["Run Service"].Stepped:Once(function() print("stepped") end)

src/ServerScriptService/Main.server.luau:
print(game:GetService("RunService").Name, game:FindFirstChild("Run Service"))

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Commands: studio play . a ; studio check .

CE QUE DIT LE STUDIO : play: @error ... Run Service is not a member of DataModel "Game", did you mean RunService? and RunService nil. check: « Run Service » n'existe pas (DataModel) : RunService ?

ROBLOX : stepped, and the name printed is "Run Service", with a space: it is the Name of this service, and game[...] and FindFirstChild search by Name. GetService("Run Service") stays an error there, as here.

CERTITUDE : Nearly sure: a well-known exception, used by a public car chassis.
POIDS : 1 received game: 21 of its 23 check traps are this false alarm, and the driving script of every car stops.

### CAS 8 — CFrame.new(x, y, z) refuses nil and objects, while Vector3.new, Vector2.new, UDim2.new and Color3.new read nil as 0
src/ServerScriptService/Main.server.luau:
local v = Instance.new("NumberValue")
print("nil", pcall(function() return CFrame.new(0, nil, 0) end))
print("object", pcall(function() return CFrame.new(v, v, v) end))
print("vector nil", pcall(function() return Vector3.new(0, nil, 0) end))
print("vector object", pcall(function() return Vector3.new(v, v, v) end))

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : nil false ... CFrame.new needs a number, got nil / object false ... CFrame.new needs a number, got Instance / vector nil true 0, 0, 0 / vector object false ... Vector3.new needs a number, got Instance. Same in the version of 2 January.

ROBLOX : Most likely 0, 0, 0 in every case. Clue: in two real games a line gives three NumberValue objects to CFrame.new on the only path of the main action, just before the animation that reads their .Value, and both games have been reworked around it. I read that line: if Roblox refused it, that action could never work online.

CERTITUDE : Unsure. The four lines above, pasted once in Roblox Studio, settle it. Do not change the simulator before. Sure only that the simulator treats nil in two different ways.
POIDS : If Roblox accepts it: the main action of 2 real games is blocked in the simulator, and it gives 14 errors at the start of a third. If Roblox refuses it, these are 3 real defects.

### CAS 15 — Old names of enumeration items that Roblox still takes are errors: GothamSemibold, Aluminum, KeyCode.Touch, SurfaceType.Bumps, Axis.Top...
src/ServerScriptService/Main.server.luau:
print(pcall(function() return Enum.Font.GothamSemibold end))
print(pcall(function() return Enum.Font.Montserrat end))
print(pcall(function() return Enum.Material.Aluminum end))
print(pcall(function() return Enum.KeyCode.Touch end))
print(pcall(function() return Enum.SurfaceType.Bumps end))
print(pcall(function() return Enum.Axis.Top end))
print(pcall(function() return Enum.ContextActionPriority.Default end))
print(pcall(function() return Enum.AccessoryType.TeeShirt end))
print(pcall(function() return Enum.RaycastFilterType.Blacklist end))

Commands: studio play . a ; studio api check .

CE QUE DIT LE STUDIO : play: false for the first eight (« GothamSemibold is not an item of Enum.Font, did you mean GothamBold? »), true for Blacklist. api check: « GothamSemibold » est déconseillé (Enum.Font) : écrire GothamMedium.

ROBLOX : They are all still taken: GothamSemibold is GothamMedium. The studio already has the list, "Old=New: an item that was renamed, and that Roblox still takes", read from the types of Roblox: studio/api/forgotten.blood, FORGOTTEN_ITEMS. REPAIR: give this list to the simulator.

CERTITUDE : Sure: two tools of the studio contradict each other, and the list comes from the API of Roblox itself.
POIDS : 1 received game (4 uses): it stops a very common menu library a second time, hidden behind the missing scroll bar images.

### CAS 17 — An int32 attribute (type 4) cannot be read, and every attribute written after it on the same object is lost
place.rbxlx whose Lighting holds AttributesSerialize = base64 of: 2 attributes, "Level" type 4 value 4 (4 bytes), then "Zone" type 2 text "harbor".
src/ServerScriptService/Main.server.luau:
print("Level", game.Lighting:GetAttribute("Level"), "Zone", game.Lighting:GetAttribute("Zone"))

Commands: studio import place.rbxlx JEU ; studio play JEU a

CE QUE DIT LE STUDIO : warn: an attribute of Lighting cannot be read by the simulator, then Level nil Zone nil.

ROBLOX : Level 4, Zone harbor. REPAIR: studio/sim/existing_world.blood, the table of readers just before that message (it has 2, 3, 5, 6, 9, 10, 14 to 17, 20, 21, 23, 25, 27, 28, 33): add [4] = function() return take("i4") end.

CERTITUDE : Sure for the format: seen in the bytes of a place, and read by Lune (first person). The case was run again here.
POIDS : At least 4 of the 14 real games have it in Lighting. Only a warning today, but the game's own attributes that follow are lost.

### CAS 21 — The error given by coroutine.resume names an internal line of the simulator
src/ServerScriptService/Main.server.luau:
local function bad() local x return "time: " .. x end
print("pcall ", select(2, pcall(bad)))
print("resume", select(2, coroutine.resume(coroutine.create(bad))))
print("closed", select(2, coroutine.resume(coroutine.create(function() error("closed") end))))

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : pcall src/ServerScriptService/Main.server.luau:1: attempt to concatenate string with nil / resume Main:19005: attempt to concatenate string with nil / closed Main:19007: closed. coroutine.wrap and xpcall are right.

ROBLOX : The three name the script and its line (ServerScriptService.Main:1: ...).

CERTITUDE : Sure: pcall, xpcall and coroutine.wrap translate the same error. The number 19007 was not read from a run of exactly these lines: my run had the « closed » line four lines lower and gave 19011.
POIDS : 1 received game: 4 warnings impossible to trace, which hide a real defect (a time never counted). Many coroutine libraries show their errors through resume.

### CAS 22 — Writing Attachment.WorldPosition or WorldCFrame without a part as parent breaks the script
src/ServerScriptService/Main.server.luau:
local a = Instance.new("Attachment")
a.WorldPosition = Vector3.new(4, 5, 6)
a.Parent = workspace.Terrain
print("kept", a.Position)

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : @error ... Main.server.luau:2: attempt to index nil with 'CFrame'. The same with WorldCFrame. In a Model: CFrame is not a member of Model "Model" in the simulator. Reading WorldPosition without a parent works.

ROBLOX : Accepted: without a parent the two frames are the same, so Position becomes 4, 5, 6. CAUSE: studio/sim/existing_classes.blood:1090 and :1091 read item.Parent.CFrame without the test that lines 1084 and 1085 have for reading.

CERTITUDE : Nearly sure: the property is not read-only in references/api.txt:263 and 265, and the message shows a fault of the engine code, not a rule.
POIDS : 1 received game: stops its scenery script, in two places.

### CAS 24 — A character that falls out of the world keeps its body until it comes back
A place with nothing in it. src/ServerScriptService/Main.server.luau:
local floor = Instance.new("Part") floor.Anchored = true floor.Size = Vector3.new(50, 1, 50) floor.Parent = workspace
game.Players.PlayerAdded:Connect(function(player)
	player.CharacterAdded:Connect(function(body)
		body:WaitForChild("Humanoid").Died:Connect(function()
			task.wait(1)
			print("one second after", body:FindFirstChild("HumanoidRootPart"), body:FindFirstChild("Head"))
		end)
		task.wait(1)
		floor:Destroy()
	end)
end)

play/a.play: join Ana / wait 8 / expect-seen server Players/Ana
Command: studio play . a

CE QUE DIT LE STUDIO : died Ana, then one second after HumanoidRootPart Head. An ordinary part that falls with it is removed, as it should be.

ROBLOX : one second after nil nil: parts under FallenPartsDestroyHeight are destroyed. A script that reads character.HumanoidRootPart during those seconds stops online, and nothing shows it here.

CERTITUDE : Sure that the parts are removed (the rule of FallenPartsDestroyHeight, which the simulator quotes itself for other parts). Unsure of the order between Died and the removal.

The first form of the case (« go » beyond the floor) does not fall: studio/sim/README.md:340 says so on purpose. This one does.
POIDS : No error shown, and that is the problem: it hides a real defect of 2 real games.

### CAS 26 — MakeJoints does nothing and does not say so
src/ServerScriptService/Main.server.luau:
local post = Instance.new("Part") post.Name = "Post" post.Anchored = true post.Size = Vector3.new(2, 2, 2) post.Position = Vector3.new(0, 30, 0)
post.BackSurface = Enum.SurfaceType.Hinge post.Parent = workspace
local gate = Instance.new("Part") gate.Name = "Gate" gate.Size = Vector3.new(2, 2, 2) gate.Position = Vector3.new(0, 30, 2) gate.Parent = workspace
post:MakeJoints()
print("joints", #post:GetJoints())
task.wait(1) print("gate", gate.Position)

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : joints 0, then the gate has fallen from 30 to 6.2 after one second, without one word. Same in the version of 2 January: studio/sim/existing_classes.blood:446, MakeJoints = noop.

ROBLOX : A hinge is made, and the gate stays and turns. The method is deprecated and still there (references/api.txt:835). At least: warn once « MakeJoints fait des joints chez Roblox, pas ici ».

CERTITUDE : Fairly sure for the hinge: a public car chassis builds its wheels like this. Sure that the silence is wrong.
POIDS : 1 received game, behind its other errors: the arms of the wheels fall out of the world and give about 1700 errors.

### CAS 27 — Vector3.zero.Unit gives 0, 0, 0
src/ServerScriptService/Main.server.luau:
print("unit", Vector3.zero.Unit, Vector2.zero.Unit)
print("normalize", vector.normalize(vector.zero))

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : unit 0, 0, 0 0, 0 / normalize nan, nan, nan. Same in the version of 2 January: studio/sim/existing_types.blood:122 and :186 choose 0 on purpose.

ROBLOX : unit nan, nan, nan: a division by a length of 0. To change only after the case on numbers without end, or plays will stop instead of showing where the NaN comes from.

CERTITUDE : Fairly sure: known behaviour of .Unit, and the official vector.normalize gives nan. One line in Roblox Studio settles it.
POIDS : No error in the real games. It hides the usual defect « the player disappears when two points are the same ».

### CAS 28 — An accessory put on a figure does not go to its head
src/ServerScriptService/Main.server.luau:
local statue = Instance.new("Model") statue.Name = "Statue"
local human = Instance.new("Humanoid") human.Parent = statue
local head = Instance.new("Part") head.Name = "Head" head.Size = Vector3.new(2, 1, 1) head.Anchored = true head.Position = Vector3.new(0, 20, 0) head.Parent = statue
local top = Instance.new("Attachment") top.Name = "HatAttachment" top.Parent = head
local hat = Instance.new("Accessory") hat.Name = "Cap"
local handle = Instance.new("Part") handle.Name = "Handle" handle.Size = Vector3.one handle.Position = Vector3.new(0, 30, 0)
local hook = Instance.new("Attachment") hook.Name = "HatAttachment" hook.Parent = handle
handle.Parent = hat
statue.Parent = workspace
hat.Parent = statue
task.wait(2)
print(handle.Position)

Variant: add a RigidConstraint between the two Attachments.
play/a.play: join Mia / wait 2 / expect-seen server Players/Mia

CE QUE DIT LE STUDIO : 0, 30, 0: the hat hangs ten studs above the head. With the RigidConstraint: the same, and warn: RigidConstraint does not move a character in the simulator: Part "Head". Between two ordinary parts the same constraint does bring the second one to the first. Same in the version of 2 January: AddAccessory only changes the parent (existing_classes.blood:1470).

ROBLOX : The hat is welded to the head by the two Attachments of the same name, and the constraint would hold it there as well.

CERTITUDE : Fairly sure, not tried in Roblox. This replaces the « useless warning » of the first report: the warning is true, and it looked useless only because the hat was already in place.
POIDS : 1 received game shows the warning, once per play, with a right picture because its hats were saved in place. Light.

### CAS 29 — PromptGamePassPurchase and PromptProductPurchase without the player give a message that explains nothing
src/StarterPlayer/StarterPlayerScripts/Main.client.luau:
print(pcall(function() game:GetService("MarketplaceService"):PromptGamePassPurchase(12345) end))
print(pcall(function() game:GetService("MarketplaceService"):PromptProductPurchase(12345) end))
print(pcall(function() game:GetService("MarketplaceService"):PromptPurchase(12345) end))

play/a.play: join Mia / wait 2 / expect-seen server Players/Mia
Command: studio play . a

CE QUE DIT LE STUDIO : table index is nil / attempt to index number with 'UserId' / a purchase prompt needs a Player, got 12345. Only the third is clear. Same in the version of 2 January: studio/sim/existing_services.blood, lines 389 to 392, use id and who before prompt() checks them.

ROBLOX : An error too, which says that the first value must be a Player. The stop is right, only the words are not.

CERTITUDE : Sure, run.
POIDS : 1 received game, when a button is clicked. Light.
