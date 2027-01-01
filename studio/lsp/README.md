# `studio code` : ce qu'un bon éditeur sait d'un script

Compléter, aller voir, renommer partout, dire les fautes sûres sans jouer. En Blood, pour le Luau et pour le Blood exact (`//! luau`), dans la fenêtre du studio, dans VS Code ou Neovim, et pour une IA.

```sh
build/studio code games/NOM show Boutique.give          # signature, commentaire, piège, où c'est
build/studio code games/NOM uses Boutique.give          # tous les emplois ; doubts : peut-être aussi
build/studio code games/NOM rename Boutique.give donner --write
build/studio code games/NOM complete code/server/Main.blood:12:8
build/studio code games/NOM errors                      # code 2 s'il y a une faute ; --unused : aussi ce que personne ne lit
build/studio code games/NOM outline Main.blood          # et def, types, measure
build/studio code serve                                 # le serveur LSP 3.17
```

Un endroit s'écrit `FICHIER:LIGNE:COLONNE`, ou par son nom : `Boutique.give`, `Main.blood#start`, `Part.Size`, `Workspace.Arena.Start`.

Neovim, sans rien installer :

```lua à la main
vim.lsp.config.blood = { cmd = { "build/studio", "code", "serve" }, filetypes = { "blood", "luau" }, root_markers = { "studio.game", "kit.txt", "tree.txt" } }
vim.lsp.enable("blood")
```

VS Code : n'importe quelle extension cliente LSP générique, avec la commande `build/studio code serve`. Il n'y a pas d'extension à nous.

`a-brancher.patch` ajoute le verbe `studio code`, l'aide dans la fenêtre et les pièges de `studio api check` ; sans lui, le programme est `build/bloodstudio-code`. Les mesures sont faites avec lui.

## Ce qu'il sait

- **Les objets qui existent** : `workspace.` montre la carte, `PlayerGui.` les écrans, `script.Parent.` les kits, `WaitForChild("` les enfants, `GetAttribute("` les attributs du jeu. Il lit `maps/`, `models/`, `ui/`, `code/`, `src/`, `tree.txt`, et ce que les scripts créent eux-mêmes.
- **Les types, sans qu'on écrive rien** : tables et champs ajoutés plus loin, listes, `setmetatable`, modules par `require`, valeurs rendues, paramètres d'après les appels de tout le jeu, `IsA`, `ClassName`, `typeof`. À défaut, le nom aide (`player` est un `Player`) : cela sert à proposer, jamais à accuser.
- **Un module pas encore demandé** se propose ; le choisir ajoute sa ligne `require`.
- **Les fautes** : nom jamais déclaré, ou employé avant sa ligne ; fonction absente d'un kit ; nom inconnu de Roblox ; calcul, comparaison ou appel sur une valeur qui ne le permet pas ; syntaxe, à l'endroit où il manque quelque chose ; et ce que dit `studio api check` du script seul.
- **Renommer** : refusé si le nouveau nom en cacherait un autre, ou si un seul endroit reste douteux. `--anyway` change les sûrs et laisse les douteux. Un objet de la carte se renomme avec `studio change`.

## Comment c'est fait

`words` et `read_*` lisent un fichier même à moitié écrit et gardent la place de chaque mot ; les nœuds sont ceux de `studio/convert`, qui reste seul juge de la syntaxe. `bind` trouve les portées d'un fichier, `world` les objets du jeu, `types` répond à la demande et garde ses réponses. Quand un fichier change, seuls ceux qui l'avaient regardé sont oubliés.

`nav.blood` est la seule recherche des noms dans les scripts : `Session.uses_of`, `rename_target`, `rewritten`. Qui renomme un objet de carte ou une fiche l'appelle avec `.Thing { inst }` pour savoir quels scripts le nomment, au lieu d'en écrire une autre.

## Mesures

Le 1er janvier 2027, 4 cœurs, sur un jeu qui contient tous les kits : 269 scripts, 46 986 lignes. `studio code JEU measure 60` refait les temps.

| Mesure | Valeur |
| --- | --- |
| Compléter, médiane / le plus lent sur cent | 0,05 ms / 1,1 ms |
| Une touche : relire, refaire toutes les fautes du fichier | 5 à 7 ms / 14 ms |
| La même touche par le protocole, `Donjon.blood` (852 lignes) | 2 à 13 ms |
| Ouvrir le jeu entier | 0,15 s |
| Mémoire | 92 à 97 Mio |
| `errors` sur tout le jeu, avec les pièges de `api` | 0,5 s |

- **Même lecture que `convert`** : 1773 scripts du dépôt sur 1773, nœud pour nœud ; 27 sont refusés par les deux.
- **Fausses alarmes : aucune** sur tous les kits, les jeux de `games/`, `tests/`, `examples/`, et 8 projets Luau publiés (750 scripts, hors du dépôt). Ce qu'il dit là est vrai : `calm_now` dans `kits/pets/code/client/PetsFollow.blood`, lu avant d'être déclaré ; `package` et `os.exit` dans des scripts qui ne vont pas dans Roblox ; un appel fermé aux jeux dans un outil de Studio. Un fichier `.spec.` n'est pas jugé sur ses noms : son lanceur d'essais les donne.
- **Renommer** : plus de 60 noms pris dans tout un jeu, puis ses parties rejouées : mêmes réponses au mot près (épreuve). À la main, 143 noms de plus, même résultat.
- **À côté de `luau-lsp` 1.71.0**, sur les mêmes scripts en Luau :

| | `studio code` | `luau-lsp analyze` |
| --- | --- | --- |
| Durée | 0,5 s | 2,8 s |
| Mémoire | 89 Mio | 134 Mio |
| 120 noms privés d'une lettre, vus | 73 | 52, tous vus aussi ici |
| `calm_now`, la vraie faute | vue | vue, à la même colonne |
| Autres erreurs de type sur les kits | 0 | 28 ; celles qui ont été lues sont fausses : `AbsoluteSize` lu sur `Instance`, `string.split` après un `typeof` |

`luau-lsp` était dans son mode normal, sans `--!strict`. En mode strict il verrait plus, et se tromperait plus.

## Ce que l'original sait faire

Lu : `luau-lsp` à la révision `2b12226` (MIT), sa liste de fonctions ; `blud` à `9b8c118` (MIT), déjà noté dans `references/projets.blood`. Aucune ligne n'en est copiée : le serveur est écrit d'après la norme LSP 3.17.

| `luau-lsp`, `blud`, VS Code | Utile à Roblox | Ici | Preuve |
| --- | --- | --- | --- |
| Diagnostics | oui | oui, seulement les sûrs | `game_tests`, mesures |
| Compléter | oui | oui, avec les objets du jeu et le `require` | `game_tests` |
| Survol, commentaires | oui | oui, avec le piège connu et le côté serveur ou joueur | `game_tests` |
| Signature pendant qu'on tape | oui | oui | `game_tests` |
| Définition, définition du type | oui | oui, aussi dans une carte ou un écran | `game_tests`, `server_tests` |
| Emplois, surlignage | oui | oui | `server_tests` |
| Renommer | oui | oui, refuse dans le doute | jeu rejoué |
| Corrections | oui | bon nom, `require` manquant, nom déconseillé | `server_tests` |
| Contour, symboles du jeu, plier, choisir plus large | oui | oui | `server_tests` |
| Couleurs, genres de noms, appels | oui | oui | `server_tests` |
| Types montrés dans le texte | oui | variables ; pas les paramètres aux appels | `server_tests` |
| Carte des sources de Rojo | oui | inutile : le dossier du jeu la donne. Un projet Rojo passe par `studio import` | |
| Plugin qui lit la place ouverte | oui | non : `tree.txt` après `studio pull` | |
| `require("./module")`, alias de `.luaurc` | peu | non : aucun jeu du studio n'en a | |
| Types écrits : génériques, unions, fonctions | oui | en partie : union réduite, génériques ignorés ; ils servent à proposer | |
| Mode `--!strict` | oui | non : il accuse sans preuve | |
| Liens de documents | non | non : « définition » y mène | |
| Mise en forme | oui | non : tâche à part | |
| Envoi des pannes par Internet | non | jamais | |

## Limites

- L'ancien Blood, sans `//! luau`, n'est pas lu : il n'y en a plus dans les kits.
- Ce que reçoit une fonction donnée à un kit (`Kit.on_get({ player, item => … })`) n'a que son nom pour type.
- Une place `.rbxl` posée dans un jeu n'est pas ouverte : ses objets viennent de `tree.txt`.
- `errors` ne dit pas qu'une valeur peut être `nil` : `FindFirstChild("X").Size` passe.
- Essayé par le protocole avec un client écrit pour l'épreuve ; ni VS Code ni Neovim n'ont été lancés.
- Les fautes de `api` dans l'éditeur regardent un script à la fois ; `studio api check` voit tout le jeu.
