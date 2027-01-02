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

Tant que `studio/forge` ne connaît pas ce mot, écrire `build/bloodstudio-terrain` à la place de `build/studio terrain`.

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

**Dans `studio play`, `Terrain` ne fait encore rien.** `sim.blood` donne le sol prêt à brancher (`terrain.SIM`, en Luau rangé dans un fichier Blood) : lire, remplir, creuser, hauteur, eau, rayon. Ses réponses sont comparées à celles de Blood.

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
| Rustudio : lecture et écriture de cubes depuis un script, rayons | oui | `terrain.SIM`, pas encore branché | `cli/run_tests` : 6 400 réponses égales |
| Rustudio : opérations `…Async_beta` | non : éteintes dans Roblox | | |
| Rustudio : poussée de l'eau sur les objets | oui | manque : c'est à la physique de `studio/sim` | |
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
