# `studio api` : un nom que Roblox ne connaît pas est refusé avant de jouer

```sh
build/studio api check games/NOM        # fichier, ligne, nom, et le nom le plus proche ; code 2 s'il y a une faute
build/studio api lines games/NOM        # les fautes seules : fichier, ligne, texte, séparés par des tabulations
build/studio api show Player Load       # ce que Roblox connaît d'une classe, d'un type, d'une énumération
build/studio api measure games/NOM      # abîme chaque nom du jeu, un par un, et compte ceux qui sont vus
```

Lit les scripts (Blood, Blood exact, Luau) et les écrans `.ui`, avec la table `references/api.txt`, cherchée à côté de `build/` ou dans `$BLOODSTUDIO_API`.

| Dans la réponse | Sens |
| --- | --- |
| `faults` | Roblox s'arrête : nom inconnu, classe qui ne se crée pas, énumération inconnue, lecture seule, fermé aux jeux, mauvais usage |
| `old` | marche, mais déconseillé ; `near` dit quoi écrire quand on le sait |
| `doubts` | absent de la table, sans preuve suffisante : à vérifier, ne fait pas échouer |
| `skipped` | script qui ne se lit pas : rien n'en est dit |
| `names` | noms dont le type est sûr ; des autres, rien n'est dit |

## Ce qui est sûr

Le type vient de `Instance.new`, `GetService`, `FindFirstChildOfClass`, `:IsA`, `ClassName ==`, des propriétés, des méthodes, des paramètres d'un événement, des fonctions locales (ce qu'elles reçoivent et rendent) et des enfants d'un écran `.ui`. Il suit les variables. Dès qu'une variable peut recevoir autre chose, son type est perdu.

- « Au moins un `BasePart` » n'est pas « un `Part` » : ce qu'une classe du dessous possède ne donne rien.
- Un nom **lu** peut être un enfant : il n'est dit que s'il ressemble à une lettre près à un vrai nom, et n'est écrit nulle part ailleurs dans le jeu.
- Une annotation (`x :: Frame`) est une promesse, pas une preuve.
- Dans `pcall`, un nom en lecture seule ou fermé n'est pas une faute : le jeu essaie.

## Mesures

- Fausses alertes : aucune sur `games/`, `kits/`, `examples/`, les jeux de `tests/` et sept jeux faits par fiche. Témoin extérieur, hors du dépôt : 80 paquets Luau publiés, 1344 scripts, 18 269 noms vérifiés, une alerte, juste (`Workspace:StepPhysics` est fermé aux jeux).
- Fautes vues quand on retire une lettre, sur les 33 kits : énumérations 100 %, classes 97 %, événements 90 %, méthodes 79 %, propriétés écrites 74 %, propriétés lues 30 %. Les noms du jeu qui s'écrivent comme ceux de Roblox (`Settings.Name`) comptent comme manqués.

## Limites

- Le paramètre d'une fonction donnée à un autre module, et un objet rangé dans une table, n'ont pas de type.
- La table est celle de Studio 0.751. La documentation de Roblox oublie de vrais noms (`FontWeight`, `PartType.Capsule`, 48 noms d’énumération changés) : `forgotten.blood` les garde, lus dans `@rbxts/types` 1.0.966, pour ne jamais les dire faux. Un nom plus récent que ces deux sources serait refusé : refaire la table.
- La liste des remplacements (`near.blood`) est écrite à la main ; un test vérifie que chaque ancien nom est bien déconseillé et que le nouveau existe.
- Une valeur d'un mauvais type (`part.Size = 3`) n'est pas regardée.
