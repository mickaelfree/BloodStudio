# `studio api` : un nom inconnu ou une mauvaise valeur se voit avant de jouer

```sh
build/studio api check games/NOM        # fichier, ligne, nom, et le nom le plus proche ; code 2 s'il y a une faute
build/studio api lines games/NOM        # les fautes seules : fichier, ligne, texte, séparés par des tabulations
build/studio api show Player Load       # ce que Roblox connaît d'une classe, d'un type, d'une énumération
build/studio api show Part.Size         # un seul nom : signature, exemple en Luau et en Blood, piège connu, côté
build/studio api measure games/NOM      # abîme chaque nom du jeu, un par un, et compte ceux qui sont vus
```

Lit les scripts (Blood, Blood exact, Luau) et les écrans `.ui`, avec la table `references/api.txt`, cherchée à côté de `build/` ou dans `$BLOODSTUDIO_API`.

| Dans la réponse | Sens |
| --- | --- |
| `faults` | Roblox s'arrête : nom inconnu, classe qui ne se crée pas, énumération inconnue, lecture seule, fermé aux jeux, mauvais usage, mauvaise valeur, nombre de valeurs, mauvais côté ; `autre sens` : Roblox ne s'arrête pas, mais fait autre chose. `lines`, que `studio check` lit avant de construire, ne donne pas celles-là |
| `wants`, `got`, `good` | pour une valeur, un nombre de valeurs ou un côté : ce qui est attendu, ce qui est donné, une ligne juste dans la langue du fichier |
| `old` | marche, mais déconseillé ; `near` dit quoi écrire quand on le sait |
| `doubts` | absent de la table, sans preuve suffisante : à vérifier, ne fait pas échouer |
| `skipped` | script qui ne se lit pas : rien n'en est dit |
| `names` | noms dont le type est sûr ; des autres, rien n'est dit |

## Ce qui est sûr

Le type vient de `Instance.new`, `GetService`, `FindFirstChildOfClass`, `:IsA`, `ClassName ==`, des propriétés, des méthodes, des paramètres d'un événement, des fonctions locales (ce qu'elles reçoivent et rendent) et des enfants d'un écran `.ui`. Il suit les variables. Dès qu'une variable peut recevoir autre chose, son type est perdu.

Il suit aussi le champ d'une table, la liste remplie par `table.insert` ou `liste[i] = …`, ce que rend un module par `require`, et l'objet à qui un seul script donne un nom (`part.Name = "Portail"`, puis `FindFirstChild("Portail")`). Le champ perd son type dès qu'un autre endroit du jeu écrit un champ de même nom, ou que sa table part ailleurs ; le nom, dès qu'il est dit ailleurs, dans une carte, ou qu'il y a un modèle `.rbxm` illisible.

Ce qui est regardé d'une valeur :

- une propriété écrite, un but de `TweenService:Create`, les valeurs d'une méthode, de `Vector3.new` et des siens, de `math` et de `task` : leur type et leur nombre ;
- trois valeurs que Roblox prend et qui font autre chose : `Color3.new(200, 0, 0)`, `CFrame.Angles(0, 90, 0)`, `UDim2.new(0.5, 0.5)` ;
- un appel du serveur fait chez le joueur, et l'inverse : liste écrite à la main (`side.blood`), d'après le dossier du script.

Roblox change lui-même un nombre en texte, un texte qui porte un chiffre en nombre, un mot en énumération : rien n'en est dit. Trop de valeurs va dans `doubts` : l'appel marche. Dans `pcall`, rien n'est dit d'une valeur.

- « Au moins un `BasePart` » n'est pas « un `Part` » : ce qu'une classe du dessous possède ne donne rien.
- Un nom **lu** peut être un enfant : il n'est dit que s'il ressemble à une lettre près à un vrai nom, et n'est écrit nulle part ailleurs dans le jeu.
- Une annotation (`x :: Frame`) est une promesse, pas une preuve.
- Dans `pcall`, un nom en lecture seule ou fermé n'est pas une faute : le jeu essaie.

## Mesures

- Fausses alertes : aucune sur `games/`, `kits/`, `examples/`, les jeux de `tests/` et sept jeux faits par fiche. Témoin extérieur, hors du dépôt : 80 paquets Luau publiés, 1344 scripts, 18 269 noms vérifiés, une alerte, juste (`Workspace:StepPhysics` est fermé aux jeux).
- Trente fautes de débutant, écrites avant le code mais par l'auteur de l'outil, qui l'avait déjà lu (`fautes_tests.blood`) : une était vue, les trente le sont ; aucune fausse alerte sur les trente lignes justes. Vingt autres, écrites après et essayées sans rien changer : dix-huit vues. Une de plus depuis.
- Fausses alertes avec les valeurs : aucune sur 1266 scripts du dépôt et 36 812 noms, ni sur les sept jeux faits par fiche, ni sur 957 scripts de 64 paquets Luau publiés.
- Sur les kits : 71 % des valeurs remplacées par une table sont vues, et 76 % des appels vidés de leurs valeurs.
- Fautes vues quand on retire une lettre, sur les 33 kits : énumérations 100 %, classes 97 %, événements 90 %, méthodes 79 %, propriétés écrites 74 %, propriétés lues 30 %. Les noms du jeu qui s'écrivent comme ceux de Roblox (`Settings.Name`) comptent comme manqués.

## Limites

- Le paramètre d'une fonction donnée à un autre module, et le champ d'une table que sa fonction rend (`self.part = …`, puis `return self`), n'ont pas de type.
- Un module est trouvé par son nom de fichier ; si deux ont le même, rien n'en est dit. Une écriture `Module[clé] = …` faite depuis un autre script n'est pas vue.
- Un objet posé à la main dans Studio, hors du dépôt, avec le nom qu'un script donne à un autre, serait pris pour lui.
- `@rbxts/types` 1.0.966 dit que 36 méthodes demandent moins de valeurs que la documentation : `FEWER` (`values.blood`) les garde.
- La table est celle de Studio 0.751. La documentation de Roblox oublie de vrais noms (`FontWeight`, `PartType.Capsule`, 48 noms d’énumération changés) : `forgotten.blood` les garde, lus dans `@rbxts/types` 1.0.966, pour ne jamais les dire faux. Un nom plus récent que ces deux sources serait refusé : refaire la table.
- La liste des remplacements (`near.blood`) est écrite à la main ; un test vérifie que chaque ancien nom est bien déconseillé et que le nouveau existe.
- Les exemples courants et les pièges (`examples.blood`) sont écrits à la main, sans avoir été essayés chez Roblox ; un test vérifie que leurs noms existent et que chaque exemple, fabriqué ou non, se lit et passe le contrôle.
- Aucune faute de cette liste n'a été comparée au message du vrai Roblox.
