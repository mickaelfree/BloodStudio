-- Without care, this fails when the screen of a leaving player is destroyed.
script.Parent:GetPropertyChangedSignal("Parent"):Connect(function() print(script.Parent.Parent.Name) end)
game.Players.LocalPlayer.AncestryChanged:Connect(function() print("the client is still here") end)
