# Le terrain : le sol lisse de Roblox

```sh
build/studio terrain ile                      # un mot : essaie, mesure, n'écrit rien
build/studio terrain ile ILE.rbxl             # une place neuve, que l'on ouvre dans Roblox Studio
build/studio terrain FICHE.terrain PLACE      # depuis une fiche ; une place déjà là (.rbxl ou .rbxlx) garde tout le reste
build/studio terrain lire PLACE               # mesure le terrain d'une place
build/studio terrain geste PLACE 'creuser 10 20 30 12'        # change ce coin, et lui seul
build/studio terrain peindre FICHE PLACE 'gonfler 0 10 0 40'  # le même geste, gardé dans la fiche
build/studio terrain jouer PLACE - 'depart 0 0' 'aller 40 0' 'attend marche'
build/studio terrain cout FICHE               # ce que coûte chaque choix
```

## Dans un jeu

```sh
build/studio check games/NOM                                  # lit terrain/*.terrain, dit chaque faute avec sa ligne
build/studio terrain jeu games/NOM                            # les fiches, celles qui viennent d'être refaites, le poids
build/studio terrain hauteur games/NOM 20 40                  # le sol sous ce point, sa matière, l'eau au-dessus
build/studio terrain poser games/NOM [NOM…] [--write]         # monte ou descend ce qui est sous terre ou flotte
build/studio terrain peindre games/NOM 'creuser 10 20 30 12'  # un geste, gardé dans terrain/Retouches.terrain
```

- `terrain/NOM.terrain` : une fiche, comme plus bas. `studio build` met le sol dans la place, `studio play` y marche. Sans carte ni départ, le `Depart` de la fiche suffit.
- **Plusieurs fiches font un seul sol.** `decalage 1024 0 0` pose l'une à côté de l'autre. Une fiche qui change est refaite seule : les autres sont gardées dans `build/garde/terrain`. Supprimer ce dossier ne change que le temps.
- **Les gestes d'une main** vont dans `terrain/Retouches.terrain`, dont la ligne `cubes dessous` veut dire « par-dessus toutes les autres fiches ». Creuser ne refait donc aucune île. Dans la fenêtre : Plus, puis « Creuser et peindre le sol » (`studio/desk/README.md`).
- **Un objet sous terre ou qui flotte** est dit par `studio check`, dans `traps`, avec combien le monter ou le descendre. Ce qui se touche compte pour un seul objet ; à plus de 60 studs du sol, c'est voulu ; ce qui est invisible n'est pas regardé.
- **Un jeu reçu de Roblox** garde son sol octet pour octet, même dans un format que personne ne lit ici. `studio terrain peindre` le change sans toucher à `base/Place.rbxl`.
- **Un sol d'ailleurs** dans un jeu neuf : `studio terrain sortir PLACE.rbxl games/NOM/terrain/Sol.cubes`, puis une fiche de deux lignes, `terrain Sol` et `cubes Sol.cubes`.

- **Un jeu entier depuis une fiche** : la ligne `terrain ile` dans `studio.fiche`, puis `studio game`. Voir `studio/game/README.md`.
- **Une matière d'un coup** : `remplacer sol Snow haut 90 999 pente 0 40` enneige tous les sommets doux. Devant `haut` et `pente`, un endroit si l'on veut : `X Y Z R` ou `X Y Z L H P`. La pente est celle de la surface vue d'en haut : sous un surplomb, c'est celle du dessus.
- **La couleur de l'eau et des sols, les nuages** : `maps/NOM.light`, voir `studio/theme/README.md`.
- **`StreamingEnabled`** : dès 1024 studs de sol, la place l'active, avec 128 studs toujours là et 512 reçus. Dans `studio.game`, `streaming non`, ou `streaming oui 128 1024`. Un script de joueur doit alors attendre les objets lointains (`WaitForChild`) ; `studio play` joue cette attente, et `studio check` montre les chemins directs dans `traps`. Un groupe qui ne doit jamais partir : `persistent` dans son `.scene`.
- **`telephone`**, dans les réponses, compte ce qu'un joueur reçoit à la fois : `sol` et `eau` à part, `rayon` et `StreamingEnabled` lus dans la place, et `dit_par` qui dit où. Sans streaming, c'est tout le sol.
- **Un départ fermé** par des murs ou par la mer est refusé, sauf si la fiche dit `clos oui`.

| Ce que Roblox fait | Ici | La preuve | Ce qui manque |
| --- | --- | --- | --- |
| Un personnage marche, grimpe, glisse, tombe et se pose | oui | `sim/ground_tests` : colline, falaise, `MaxSlopeAngle`, trou creusé sous les pieds | un mur commence à 2,75 studs de haut pour un de côté : choisi ici |
| Il nage, et plonge vers ce qui est sous l'eau | oui, à 11,12 studs par seconde, état `Swimming` ; `MoveTo` vers un point à plus de 3 studs sous la surface plonge, et le corps laissé là remonte | `sim/ground_tests`, `desk/walk` | remonter seul, et à cette vitesse, est choisi ici : pas vérifié dans Roblox. Comme dans Roblox, personne ne se noie sans un script ; une berge à pic ne se monte pas sans sauter |
| Une pièce libre se pose, glisse, roule ; le bois flotte, la pierre coule | oui | `sim/ground_tests` : pile, balle à 900 studs par seconde, large dalle | le sol est pris comme des plaques, une ou quatre par pièce ; pas de plafond de grotte pour une pièce |
| `Raycast`, `Touched`, `FloorMaterial` | oui ; `IgnoreWater` aussi | `sim/ground_tests` | `Spherecast` et `Blockcast` sont un simple rayon ; `GetPartsInPart` ne rend pas le `Terrain` |
| `FillBlock` `FillBall` `FillCylinder` `FillWedge` `FillRegion` `ReplaceMaterial` `Clear` `ReadVoxels` `WriteVoxels` `ReadVoxelChannels` `WriteVoxelChannels` `CopyRegion` `PasteRegion` `CountCells` `WorldToCell…` | oui | `sim/ground_tests` ; formes comparées à Blood dans `cli/run_tests` | le `Max` de `CopyRegion` est pris comme compris dans la région : pas vérifié dans Roblox. `WaterColor` changé par un script ne se voit pas |
| Ce qu'un joueur creuse seul reste chez lui, ce que le serveur creuse arrive chez tous | oui | `sim/ground_tests`, deux joueurs | |
| Le sol qui change se voit | oui : `replay`, `film`, `vitrine`, fenêtre | `render`, `jeu/branch_tests` : image avant et après ; images regardées | un nouveau morceau reste en mémoire jusqu'à la fin de la partie |
| `SetMaterialColor` se voit, `GetMaterialColor` lit les couleurs de la place | oui | `sim/ground_tests`, `render` | |
| L'éditeur : peindre, creuser, lisser, annuler | oui, dans la fenêtre | `desk/soil_tests` : trois gestes, trois annulations, à l'octet | pas de rond sous la souris |
| `studio robot` connaît les chemins sur le sol | oui, autour de ce que le jeu y a posé, sur un sol de n'importe quelle taille | `jeu/branch_tests` : deux sols, 256 et 1536 studs ; une pièce au sol est prise, celle du pilier est dite hors d'atteinte | un jeu étalé sur plus de 630 studs : le robot y marche mais le dit « pas sûr », comme sur des blocs ; au-delà de 4000, rien n'est dit des passages |

Tant que `studio` ne connaît pas ce mot, écrire `build/bloodstudio-terrain` à la place de `build/studio terrain`.

`studio terrain` seul dit tout ; `mots`, `gestes`, `formes`, `parties` donnent chaque mot avec une ligne juste. `--image CARTE.png` : la carte vue d'en haut. Exemples : `exemples/`.

## Une fiche

```
terrain Crique
forme ile
taille 1024
relief 140
rivieres 2
depart 0 300
lieu Phare 220 -180 16
chemin Depart Phare
plante Sapin 10 pente 0 30 haut 6 110 eau 8 999
```

- **Depuis** un mot (onze formes), une image de hauteurs (`hauteurs sol.png 0`), un dessin en couleurs (`dessin carte.png`), ou des formes tracées à la main (`forme dessin`, puis `contour`, `crete`, `colline`, `lac`, `riviere`).
- **Ce qui use** : `erosion eau 60`, `erosion vent 50 ouest`, et les éboulis qui suivent la pluie. Une image n'est pas usée, sauf si la fiche le demande.
- **Les chemins se montent** : la route évite les pentes, fait des lacets s'il le faut, passe les rivières à gué et la mer sur une digue. Sans aucun lieu, un chemin va au sommet.
- **Un lieu est posé sur le sol écrit**, après les gestes. Sont refusés, avec la raison : un lieu sans sol ou sous plus de 3 studs d'eau, un départ qu'un geste enferme, un sol qui descend sous -34 studs. Sur une place déjà faite, `notes` (ou `arrivees`) dit le `SpawnLocation` qu'un geste enterre, noie ou laisse en l'air ; il n'est pas déplacé, sauf celui que le studio a posé, `Depart`, quand la fiche est réécrite : il monte ou descend avec le sol.
- **Rien n'est écrit si un lieu n'est pas atteint.** La preuve relit les cubes du fichier, pas la fiche : à pied, sans sauter, jamais plus de 45 degrés.
- La fiche la plus fausse dit toutes ses erreurs d'un coup, avec leur ligne et une ligne juste. Même fiche, mêmes octets.

## Ne refaire que le coin changé

Un bloc fait 32 x 32 x 32 cubes de 4 studs. Il garde ses octets tant qu'il n'est pas touché.

- En commande : `geste` ou `peindre`. La réponse donne `zone` (la boîte à redessiner, en studs) et `blocs_changes`. 25 ms sur 1 024 studs, 0,3 s sur 4 096, lecture et écriture de la place comprises.
- En Blood : `let blocs = grid.stroke("creuser 10 20 30 12")?` rend la liste des blocs changés, sans fichier.
- Le coin changé dans la place est, à l'octet près, celui de la fiche refaite en entier.
- Changer une autre ligne de la fiche refait tout ; `grid.unlike(avant)` dit quels blocs sont à redessiner.

## Ce que cela pèse

| `montagnes` | temps | mémoire | place | triangles | à moins de 512 studs du joueur, au pire |
| --- | --- | --- | --- | --- | --- |
| 2 048 | 1,3 s | 13 Mio | 0,9 Mo | 1,5 million | 414 000 |
| 4 096 | 2,9 s | 37 Mio | 3,6 Mo | 5,5 millions | 396 000 |
| 8 192 | 9,1 s | 139 Mio | 14,1 Mo | 21,6 millions | 397 000 |
| 16 384 | 30 s | 486 Mio | 53,6 Mo | 84 millions | 391 000 |

- Un seul bloc est ouvert à la fois ; `--memoire N` refuse avant de commencer ce qui dépasserait N Mio (400 sans ce mot, donc 16 384 studs demandent `--memoire 500`).
- `StreamingEnabled` est mis dans une place neuve dès 1 024 studs : un téléphone ne reçoit alors que ce qui est près de lui.
- Le repère de 500 000 triangles est le nôtre : **il n'a pas été mesuré sur un téléphone**. Les triangles sont comptés sur les faces des cubes, dessous et côtés compris.
- Une île de 1 024 studs, selon `cout` : la mer fait 19 % des triangles et un tiers du fichier ; grottes, rivières et érosion, moins de 2 % chacune.

## Jouer

`jouer` met un corps dans le sol : il marche (16 studs par seconde), tombe, saute, nage (11,12), creuse, et s'arrête devant un mur. `attend …` contrôle. Rien n'est écrit dans la place.

Limites : un corps à la fois ; un mur commence à 2,3 studs de marche, alors que Roblox laisse monter des pentes plus raides (89 degrés) ; on ne se noie pas. Le sol est pris entre les quatre milieux de cubes les plus proches, sans le petit décalage de certaines matières.

Le même sol est dans `studio play` : `sim.blood` (`terrain.SIM`, en Luau rangé dans un fichier Blood) donne les cubes à `studio/sim`, et ses réponses sont comparées à celles de Blood.

## Ce que les originaux savent faire

Basalt `9c9b104` (MIT), Rustudio `a00f0eb` (GPL-3.0). « Non » : rien à en faire ici.

| L'original | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| Rustudio : lire et écrire `SmoothGrid` | oui | `grid.blood`, sans perte | `grid_tests` : octets identiques, lus aussi par `render` |
| Rustudio : écrire `PhysicsGrid` | oui, sinon les personnages du serveur traversent le sol | `Grid.physics` | `relief_tests` : réécrit après un changement ; pas comparé à un fichier de Roblox |
| Rustudio : `FillBall`, `FillBlock`, `FillCylinder`, `FillWedge`, `ReplaceMaterial` | oui | `shape.blood` | `shape_tests` |
| Rustudio : pinceaux dessiner, sculpter, lisser, aplanir, peindre | oui | `creuser remplir gonfler user lisser aplanir peindre`, refaits plus simplement | `shape_tests` ; pas les mêmes nombres que l'éditeur de Roblox |
| Rustudio : niveau de la mer, copier, tourner une région | oui | `eau`, `assecher`, `copier` | `shape_tests` |
| Rustudio : changer la taille d'une région copiée, la tourner sur les autres axes | peu | manque : aucun besoin montré | |
| Rustudio : image de hauteurs et carte de couleurs | oui | `hauteurs`, `dessin` | `relief_tests`, `cli/run_tests` : aller et retour |
| Rustudio : les neuf biomes du générateur de Roblox | non : sans rivières, chemins ni preuve | onze formes à nous | `relief_tests`, trois graines chacune |
| Rustudio : dessiner le sol, l'eau, l'herbe | oui | déjà fait dans `studio/render` ; `--image` en plus | images regardées |
| Rustudio : charger et oublier les blocs selon la caméra, sols lointains plus grossiers | oui, dans une fenêtre | manque : c'est à `studio/render` et `studio/desk` ; `unlike` et `zone` disent quoi refaire | |
| Rustudio : lecture et écriture de cubes depuis un script, rayons | oui | oui, dans `studio/sim` | `cli/run_tests` : 6 400 réponses égales |
| Rustudio : opérations `…Async_beta` | non : éteintes dans Roblox | | |
| Rustudio : poussée de l'eau sur les objets | oui | oui, dans `studio/sim` | `sim/ground_tests` : le bois flotte, l'ardoise coule |
| Le terrain agrandi de Roblox (format 3, en niveaux) | oui, mais rare | manque : refusé avec sa raison, la place n'est pas abîmée ; aucune description publique trouvée | `grid_tests` |
| Basalt : bruit, crêtes, cinq paysages | oui | `noise.blood` (adapté), onze formes | `relief_tests` |
| Basalt : ruissellement, creusement, éboulis | oui | `erode.blood` | `erode_tests` : tout descend, rien ne se perd |
| Basalt : rivières et lacs | oui | rivières ; les lacs se tracent (`lac`), ils ne naissent pas seuls | `relief_tests` : aucune ne remonte, l'eau reste dans son lit |
| Basalt : ciel, atmosphère, rendu, exports 3D | non : Roblox dessine | | |
| Basalt : calcul sur plusieurs cœurs | peu : 0,3 s à 1 024 studs | manque | |
| Ni l'un ni l'autre : vent, grottes, chemins prouvés, plantes, corps qui joue | oui | oui | `erode_tests`, `relief_tests`, `play_tests` |

## Ce qui n'est pas prouvé

- Rien n'a été ouvert dans Roblox Studio, et aucun `SmoothGrid` écrit par Roblox n'a été trouvé dans un dépôt public : le format suit Rustudio, et `studio/render` le relit.
- Les matières après `Pavement` (23 à 30) ont un numéro estimé, comme chez Rustudio.
- `PhysicsGrid` suit Rustudio ; aucun personnage de Roblox n'a marché dessus.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `grid.blood` | les cubes, leurs octets, les blocs, les collisions |
| `shape.blood` `ground.blood` | les gestes ; où sont le sol et l'eau |
| `sheet.blood` `picture.blood` | la fiche, les mots, les gestes en texte ; les PNG |
| `noise.blood` `erode.blood` `relief.blood` | bruit ; pluie, éboulis, vent ; formes, rivières, lieux, chemins, grottes |
| `cubes.blood` `prove.blood` | des hauteurs aux cubes ; la preuve, le poids, la carte |
| `plants.blood` `play.blood` | arbres et rochers ; le corps qui joue |
| `file.blood` `sim.blood` `cli/` | la place ; le sol du simulateur ; le programme |
| `game.blood` `jeu/` | plusieurs fiches en un seul sol ; celles d'un jeu, lues et gardées |
