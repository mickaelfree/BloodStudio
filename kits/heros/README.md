# Kit `heros`

Le joueur choisit sa tenue dans l'écran ; le serveur vérifie, fait payer et garde. Le reste est dessiné par chaque ordinateur : rien d'autre n'est envoyé. Aucune image, aucun son, aucun numéro à remplir.

- **Un joueur** : ses vêtements et accessoires de Roblox sont cachés, et reviennent avec « My avatar ». Six blocs ou quinze pièces, toute taille.
- **Un marchand** : un bloc `Heros_cuistot` dans la carte. Il se tourne vers qui approche, fait signe et sourit.
- **Un pet, un ennemi** : `Pets` et `Ennemis` des réglages disent quelle créature, ou quelle tenue, les dessine.
- **Le visage** dit ce qui arrive : blessure, fatigue, chute. `Heros.face(player, "joie", 3)` pour un script.

```blood
let Heros = require(game.GetService("ServerScriptService").Heros)
Heros.give(player, "scarabee")
Heros.wear(player, "scarabee")
```

Pour changer ou ajouter une tenue : `tenues/`, `creatures/` et [`studio perso`](../../studio/perso/README.md), puis une ligne dans `HerosSettings`.

## Limites

- Jamais essayé dans Roblox Studio. Le simulateur ne fait pas suivre un morceau soudé : il prouve ce qui tient chaque morceau et où, pas l'image d'un joueur habillé qui court.
- Un avatar à la forme inhabituelle : les morceaux suivent la taille de chaque membre, pas ses courbes.
- Une marche et une respiration sont coupées en 128 poses, calculées une fois pour tous les corps du même nom et de la même taille. L'écart avec la pose exacte est d'au plus 0,04 stud (`Kept.play`). Un coup, un départ ou un arrêt est calculé exactement.
- L'aperçu de l'écran n'a pas de vrai visage : Roblox n'y dessine pas les `SurfaceGui`.
- Cet habillage est vu par les joueurs qui ont le kit, pas par un script du serveur : `player.Character` y garde son avatar.
