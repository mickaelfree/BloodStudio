# Kit `quotidien`

Un cadeau par jour, plus grand quand le joueur revient chaque jour. Les réglages sont dans `QuotidienSettings` ; les fonctions du module, en tête de `code/server/Quotidien.blood`.

## Avec les écrans du jeu

`Screen: false` dans `QuotidienSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| prendre le cadeau | `ReplicatedStorage.QuotidienTake:InvokeServer()` : vrai s'il est donné |
| le jour et le cadeau | attributs `DailyStreak` (0 : déjà pris aujourd'hui) et `DailyGift` du joueur |

## Par script

Sur le serveur, avec `local Quotidien = require(ServerScriptService.Quotidien)` :

| Pour | |
| --- | --- |
| ouvrir la fenêtre | `player:SetAttribute("OpenPanel", "Quotidien")`, d'un script du serveur ou du joueur |
| donner le cadeau | `Quotidien.take(player)` : le jour et la somme, ou `nil` s'il est déjà pris |
| savoir ce qui attend | `Quotidien.next(player)` : les mêmes, sans rien donner |
| calculer la somme | `Quotidien.set_amount(function(player, jour, cadeau) return cadeau * 2 end)` ; `Quotidien.refresh(player)` la recalcule à l'écran. Un nombre qui n'est pas entier : le cadeau des réglages est donné, avec un avertissement |

`Loop: false` : après le dernier cadeau de `Days`, c'est encore le dernier, chaque jour. Un jour manqué recommence toujours au premier.
