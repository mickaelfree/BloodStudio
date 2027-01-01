# Simulateur

Joue un jeu complet sans Roblox. Horloge virtuelle et hasard fixe : même partie, même résultat.

Deux moteurs, avec les mêmes parties et le même résultat à lire :

| Jeu | Fonction | Moteur |
| --- | --- | --- |
| Écrit en Blood | `program` | `runtime.blood` |
| Existant, écrit en Luau par d'autres | `existing` | `existing_*.blood` |

## Un fichier `play/*.play`

```
join Mia                              arrive dans le jeu
touch Mia Coin0                       va toucher un bloc
click Mia Hud.Buy                     clique sur un bouton
wait 5                                laisse passer cinq secondes
leave Mia                             quitte le jeu
give Mia Coins 500                    reçoit cette somme, sans la gagner
repeat 10 touch Mia Coin0             la même action, 200 fois au plus
expect-stat Mia Coins 1               valeur dans leaderstats
expect-text Mia Hud.Goal 1 / 5 COINS  texte affiché
expect-log Mia wins                   ligne écrite par print
expect-part Coin1                     bloc présent
expect-missing Coin0                  bloc absent
```

Pour les cas difficiles :

```
close                                 le serveur s'arrête : les fonctions de BindToClose sont appelées
datastore fail 3                      les 3 prochains appels au DataStore échouent (0 : plus aucun)
datastore slow 2                      chaque appel au DataStore prend 2 secondes (0 : tout de suite)
policy Mia ArePaidRandomItemsRestricted true   réponse de PolicyService pour ce joueur, à écrire avant `join`
```

`datastore` et `policy` ne prennent pas de temps. Sans `close`, les fonctions de `BindToClose` sont appelées à la fin de la partie, joueurs présents, avec 30 secondes au plus.

Pour un jeu existant seulement :

```
use Mia Sword                         outil, ProximityPrompt ou ClickDetector
key Mia E                             touche de Enum.KeyCode, ou MouseButton1
open Mia Quetes                       ouvre cet écran par l'attribut OpenPanel, comme le kit menu
say Mia /shop                         message dans le chat
buy Mia 501                           achète un produit ou un pass, sans payer
reset Mia                             meurt et réapparaît
touch Mia Workspace/Map/Door[2]       un chemin de tree.txt fonctionne aussi
```

`give` passe par le kit `monnaie` s'il est là, sinon il ajoute au score. Un nom inconnu ou un joueur pas encore chargé est une erreur.

Chaque arrivée, contact, clic ou autre action prend une seconde. Un contrôle se fait une demi-seconde après.

## Un jeu existant

```blood
let program = sim.existing(items)             // l'arbre complet, voir Item
let source = sim.finish(program, "", steps, stop)
// Exécuter bloodstudio-luau avec source, puis lire sa sortie d'erreur :
let result = sim.read_log(printed)
```

- **Script illisible.** Luau refuse alors tout le programme. Tant que `sim.repair(source, printed)` rend un programme, le jouer à la place : seul le script fautif s'arrête, avec son fichier et sa ligne.
- **Erreur.** `@error ServerScriptService/Main:12: SubtractAsync is not a member of Part "Door" in the simulator`. Les autres scripts continuent. `errors` les compte.
- **Numéros des blocs.** Un bloc du jeu garde le numéro de son `Item`. Un bloc créé pendant la partie reçoit un numéro plus grand que tous les autres. Seuls les blocs changés sont envoyés, 2048 au plus.
- **Trop gros.** Au-delà de 1984 Kio, scripts et objets compris, le résultat est une erreur qui donne la taille et les plus gros scripts. Repère : 14 000 blocs tournés et 10 gros scripts passent.

Simulé : scripts de tous les services habituels, `RunContext`, `Disabled`, modules par position, `_G` et `shared` séparés entre serveur et joueurs, variables globales propres à chaque script, réapparition, outils, équipes, tweens, tags, attributs, rayons, DataStore en mémoire, achats, badges, JSON, clavier.

Une boucle `while task.wait() do` commence à 30 tours par seconde, puis ralentit à 10 après 600 tours et à 2 après 1600. Le temps rendu par `task.wait` reste juste. Dix minutes de jeu avec cent boucles se jouent en moins d'une seconde.

## Une partie qui reste ouverte

`bloodstudio-luau --live --game` charge le jeu une fois, puis avance pas à pas. Les ordres et les réponses sont dans `docs/PLAY.md`.

```blood
let source = sim.live(program, parts, files)  // files : (chemin dans le jeu, fichier du projet)
```

`STUDIO_PLAY_PROGRAM=SORTIE studio play JEU` écrit ce programme sans jouer les parties de `play/`. `STUDIO_PLAY_PARTS=FICHIER` donne des lignes `__part` à la place du contenu de Workspace.

- **Premier pas.** Il lance les scripts, puis envoie tous les blocs visibles. Les suivants n'envoient que les changements.
- **`part`.** Trois champs suivent TRANSPARENCE : `SOLIDE TANGAGE ROULIS`. SOLIDE vaut 0 ou 1. Les angles sont ceux d'`Orientation`, en degrés.
- **Bloc transparent.** Il est envoyé avec TRANSPARENCE 1 s'il arrête le joueur ou si un script attend son contact. Sinon : `gone`.
- **`at`.** Le centre du HumanoidRootPart, dans les deux sens. Sous `FallenPartsDestroyHeight`, le joueur meurt puis revient. Un joueur mort ne reçoit pas de `at`.
- **`walk NOM VITESSE SAUT LIBRE`.** Comment la fenêtre peut déplacer ce personnage : studs par seconde, vitesse de départ d'un saut, et 0 s'il est mort ou ancré. Envoyé au début, puis à chaque changement.
- **`join`.** La position ne sert qu'à un jeu sans SpawnLocation.
- **`key`.** La touche déclenche aussi le `ProximityPrompt` le plus proche, à portée.
- **`leave NOM`** sans ID : le joueur quitte la partie.
- **Messages.** `src/ServerScriptService/Main.server.luau:12: texte`. Pour un fichier `.blood`, « (ligne du Luau produit) » suit la ligne. 100 messages par pas au plus.
- **Temps.** 20 s de calcul pour charger, 10 s pour le premier pas, 3 s pour les autres. Au-delà : `fail`, avec le script et sa ligne.
- **Interface.** Après chaque pas, `__gui()` est appelée si elle existe. Elle répond avec `say(ligne)`, numérote avec `number(item)` et lit `screen`. L'ordre `wheel` appelle `__wheel(joueur, item, crans)`.

## Limites

- Pas de physique : rien ne tombe et un contact est demandé par la partie ou vu par l'éditeur. Un bloc soudé ne suit pas l'autre.
- Serveur et clients partagent le même processus et les mêmes objets. Les règles de réplication et de sécurité de Roblox ne sont pas reproduites.
- Une fonction Roblox absente arrête le script avec une erreur, pour ne pas cacher le problème.
- 20 secondes de calcul au plus, 24 Mio de source avec `--game` (1 seconde et 2 Mio dans l’éditeur).

Pour un jeu existant :

- Écrire une propriété que Roblox ne connaît pas ne donne pas d'erreur. La lire, si.
- Une boucle sans `task.wait` arrête toute la partie après une seconde, sans nommer le script. Une partie ouverte le nomme.
- Un personnage est toujours R15, sauf avec un `StarterCharacter`. `MoveTo` va tout droit et arrive à l'heure prévue.
- Un rayon voit des boîtes et des boules. Un maillage compte comme sa boîte.
- Stop, dans la fenêtre, arrête tout de suite : `BindToClose` n'est pas appelé. Le réseau (`HttpService:GetAsync`) donne une erreur.
- `RunService:IsStudio()` répond vrai.
- Dans `studio play`, `UIListLayout` ne place pas les éléments et l'écran fait 1280 × 720. Une partie ouverte les place, à la taille de la vue.

### L'écran d'une partie ouverte

Ce qui est montré : les `ScreenGui` actifs du `PlayerGui` du premier joueur, placés directement dedans, dans un `Folder` ou dans un autre `ScreenGui` actif. Comme dans Roblox, un élément rangé sous un script, un `Configuration` ou un `UIListLayout` n'est pas dessiné. Un jeu neuf suit les mêmes règles.

**Images.** Le fichier est lu dans `$BLOODSTUDIO_ASSETS/ID`, sinon dans `~/.cache/blood-studio/assets/ID`. Rien n'est téléchargé. Cadre neutre si le fichier est absent, illisible ou de plus de 32 Mio, pour `rbxthumb://` et `rbxasset://`, et au-delà de 256 Mio d'images affichées. Une image de plus de 1024 pixels est réduite. Un fichier ajouté pendant la partie n'est lu qu'à la suivante.

**`BillboardGui` et `SurfaceGui`.** Ceux que voit le premier joueur : dans Workspace, ou dans PlayerGui avec un `Adornee`, y compris sur une pièce clonée, un `Attachment`, un `Model` ou un personnage. Le simulateur dit où ils sont ; leur contenu n'est calculé que pour la taille vue (`canvas ID L H`). 200 écrans : 9 ms quand tous changent de taille, 0,1 ms sans changement. Un bouton répond au clic si rien n'est devant lui. La molette y fait défiler une liste, et le bouton sous le pointeur est marqué. Pas encore : `SurfaceGui` courbé, `ZIndexBehavior` entre deux écrans.

Pas dessiné :

- L'écran du deuxième joueur.
- `BillboardGui` et `SurfaceGui` dans le rendu rapide (boîtes).
- Le contenu de `ViewportFrame` et `VideoFrame` : cadre neutre.
- `Rotation`, `HoverImage`, `PressedImage`.

Différent de Roblox :

- Polices : toutes en Inter, la largeur des textes change donc un peu. `LineHeight` est ignoré. Un texte riche perd ses styles.
- `UIGradient` : une seule couleur, la moyenne du dégradé.
- Coins : le même rayon aux quatre coins.
- Placement : `UITableLayout`, `UIFlexItem` et `ItemLineAlignment` sont ignorés, comme une disposition placée dans un `Folder` et une taille négative.
- La barre du haut fait 58 pixels. `ScreenInsets` est approché.
- Souris : `MouseEnter` et `MouseLeave` ne sont pas envoyés. Un appui qui bouge de plus de 4 pixels tourne la caméra. La molette sur un élément visible ne zoome pas.
- On ne peut pas écrire dans un `TextBox`.

Supposé, sans comparaison avec Roblox : un `UIScale` placé dans un `ScreenGui` ne change que les décalages, la dernière ligne d'une grille s'aligne seule, et deux écrans de même `DisplayOrder` suivent l'ordre de l'arbre.

Une partie réussie ici doit encore être essayée une fois dans Roblox Studio avant publication.

Tests : `bash tests/sim/run.sh` pour les parties, `bash tests/studio_play_gui.sh` pour l'écran. Les jeux de `tests/sim` sont écrits pour ces tests.
