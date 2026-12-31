local Migrations = require(script.Parent:WaitForChild("Migrations"))
local old = { Money = 12, Items = { "epee", "epee", "arc" } }
print(Migrations.run(old))
print(Migrations.run({ Version = 3 }), (Migrations.run({ Version = 4 })))
print(pcall(Migrations.run, { Version = 2, Items = 5 }))
print(old.Settings["music volume"], old.Settings["end"], old.Settings.sfx)
