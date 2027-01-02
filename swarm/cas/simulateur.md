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
