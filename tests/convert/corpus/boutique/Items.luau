local Items = {}

Items.epee = { nom = "Épée en bois", prix = 50, type = "arme", degats = { 4, 7 } }
Items.arc = { nom = "Arc", prix = 120, type = "arme", degats = { 6, 9 }, niveau = 3 }
Items.potion = { nom = "Potion ❤️", prix = 15, type = "soin", ["match"] = true }
Items["clé d'or"] = { nom = "Clé d'or", prix = 999, unique = true }

return Items
