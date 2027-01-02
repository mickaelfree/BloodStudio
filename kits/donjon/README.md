# Kit `donjon`

On choisit une difficulté au salon, seul ou jusqu'à quatre. La porte se ferme derrière le groupe, les ennemis arrivent, la porte s'ouvre quand la salle est vide. Coffres, salle calme, boss, sortie, récompense. Le serveur décide de tout : un joueur n'envoie que le numéro de son choix, ou 0 pour partir.

Chaque groupe joue dans sa copie, `Groups` en même temps. Elle est détruite à la fin : le suivant trouve tout neuf.

## Les salles

Sans rien de plus, elles sont tirées d'une graine parmi dix modèles (`DonjonSalles`), plus la salle calme et celle du boss. Même graine, même donjon. Avant d'être bâti, chaque donjon est parcouru case par case, avec un corps large de huit studs : entrée, sortie, coffre et place de chaque ennemi. S'il bloque, la graine suivante est prise.

Ou bien la carte a les siennes. Il suffit de nommer les blocs :

| Bloc | Rôle |
| --- | --- |
| `Salle_1`, `Salle_2`… | le sol de chaque salle, dans l'ordre ; la dernière est celle du boss |
| `Porte_1`… | la porte qui sort de la salle de ce numéro |
| `Couloir_1`… | le sol entre cette salle et la suivante, si elles ne se touchent pas |
| `Ennemi_GENRE` | dans une salle : un ennemi de cette salle. Il ne revient plus tout seul |
| `Boss_ID` | dans la dernière salle : un boss du kit `boss` |
| `Place_…` | dans une salle : une place d'ennemi, au genre choisi par `Kinds` |
| `Coffre_N`, `Calme_N` | un coffre ; une salle sans ennemi, qui soigne |
| `Depart_Donjon_1` à `_4`, `Sortie` | où l'on arrive, où l'on sort |

Ce qui est au-dessus d'un sol de salle part avec elle : murs, décor, lampes. Au démarrage, le chemin est mesuré sur les blocs, portes ouvertes ; sinon un avertissement nomme la première salle où l'on ne peut pas aller à pied. Une carte posée plus tard par un script : `Donjon.read_map()`.

## Ce qui se passe quand…

- **On tombe** : on regarde les autres, et on revient dès que la salle est vide.
- **Tout le monde tombe** : la salle recommence, neuve, `Hearts` fois. Puis c'est fini, avec la moitié de la récompense des salles ouvertes.
- **Quelqu'un part**, à n'importe quel moment : les autres continuent. Le dernier parti, la place se libère.
- **Quelqu'un traîne** : `Follow` secondes après le premier passé, il est amené.
- **On triche** : traverser une porte fermée, sauter une salle, passer sous le sol ou entrer chez un autre groupe ramène en arrière. Les ennemis d'un groupe et les autres joueurs s'ignorent.

Avec le kit `boss`, la dernière salle prend `Boss` ; sans lui, `Giant`, un ennemi seul et fort.

## Ce qu'un jeu ajoute, sans changer ce kit

Dans un script du jeu (`code/server/`), après `let Donjon = require(game.GetService("ServerScriptService").Donjon)`. La règle commune est dans [kits/README.md](../README.md#brancher-un-kit-sans-le-modifier).

| Pour… | Écrire |
| --- | --- |
| un niveau qui s'ouvre après un autre | `Donjon.add_rule({ player, level => return if level != "Hard" \|\| Donjon.wins(player, "Easy") > 0 { true } else { "Beat Easy first" } })` |
| un ticket payant | une règle qui lit `Monnaie.amount(player)`, puis `Donjon.on_start({ player, level => Monnaie.take(player, 50) })` |
| un objet dans un coffre, un son | `Donjon.on_chest({ player, room, gained => … })` ; `on_end` pour la fin |
| une annonce à chaque salle | `Donjon.on_enter({ player, room, rooms => … })` |
| compter les chutes, rendre un objet prêté | `Donjon.on_fall({ player, room => … })`, `Donjon.on_leave({ player, level => … })` |
| un jour à double gain | `Donjon.add_gain({ player, level, what => return if what == "chest" { 2 } else { 1 } })` |
| un boss par niveau, une crypte du jour | sans script, dans `Levels` : `Boss: "Crabe", Seed: "day"`. Aussi `Kinds`, `Giant`, `Reward`, `Chest` |
| un boss selon le groupe | `Donjon.before_start({ plan => if luau.len(plan.Players) > 2 { plan.Boss = "Totem" } })` |
| une salle à part | `Donjon.before_room({ room => if room.Number == 2 { room.Kinds = ["Brute"]; room.Many = 1; room.Life = 5 } })` |
| un ennemi fabriqué par le jeu | dans `before_room` : `Donjon.add_foe(room.Players[1], Ennemis.spawn("King", place))` ; la porte l'attend |
| un levier, une énigme | `Donjon.add_goal({ room => return if pulled { true } else { "Find the lever" } })` |
| un autre écran | `Screen: false`. Attributs du joueur : `InDungeonLobby`, `DungeonVote`, `Dungeon` (`ready`, `soon`, `fight`, `open`, `again`, `won`), `DungeonRoom`, `DungeonRooms`, `DungeonLeft`, `DungeonHearts`, `DungeonGoal`, `DungeonUp` ; choisir : `ReplicatedStorage.DonjonAsk.FireServer(1)`, 0 pour partir |

`Seed: "day"` change à minuit UTC : tout le monde a les mêmes salles ce jour-là, sur tous les serveurs. `Donjon.start` est un ordre du jeu : il ne demande pas les règles.

Les gardes d'un groupe s'appellent `Donjon1_Garde1`, `Donjon1_Garde2`…, comptés de nouveau à chaque salle. Si `Kinds` ne nomme aucun ennemi du jeu, ceux d'`EnnemisSettings` viennent, les plus faibles d'abord, avec un avertissement.

## Limites

- Qui quitte le jeu et revient ne retrouve pas son groupe.
- Aucun contrôle de vitesse dans une salle : seulement d'une salle à l'autre.
- Le bouton « y aller » d'un autre kit ne sort pas du donjon : `Leave` le fait.
- Avec le kit `course`, un avertissement dit que `Porte_1` n'est pas une porte de course : sans effet.
- Avec les salles de la carte, `Rooms` des difficultés ne sert pas.
- Le salon ressemble à celui de `manches`, mais n'en reprend pas le code : ce kit n'a qu'une manche à la fois pour tout le serveur, et ses fonctions de salon ne se prennent pas séparément.
- Le simulateur n'a ni chute ni vraie caméra : la caméra contre un mur et la montée de la porte sont à voir dans Roblox Studio.
