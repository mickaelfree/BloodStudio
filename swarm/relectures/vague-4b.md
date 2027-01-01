# Relecture de la vague 4b : terrain, chemins, monde, robot sur les cartes

1er janvier 2027. Base : `task/terrain-vrai`, avec `task/chemins`, `task/robot-cartes` et `claude/elegant-hopper-lkqaj4`. Rien n'est corrigé ici. Chaque faute a été refaite avec les programmes de `build/`. Les numéros de ligne sont ceux de cette branche ; les pistes n'ont pas été compilées.

| | Fautes |
| --- | --- |
| Grave | 5 : G1 à G5 |
| Important | 8 : I1 à I8 |
| Mineur | 7 : M1 à M7 |

## Grave

### G1. terrain : une taille multiple impair de 128 perd ses bords, et la réponse dit « ok »

Entrée, `t.terrain` :

```
terrain T
taille 384
forme plaine
graine 3
mer non
lieu A 0 0
```

`bloodstudio-terrain t.terrain T384.rbxl` : code 0, `"ok":true`, `"blocs":8`. La place ne fait que 256 x 256 studs.

| taille | colonnes attendues | colonnes de terre trouvées |
| --- | --- | --- |
| 384 | 9 216 | 3 970 |
| 640 | 25 600 | 15 892 |
| 896 | 50 176 | 35 720 |
| 1152 | 82 944 | 64 549 |
| 2176 | 295 936 | 257 758 |

À 256, 512, 768 et 1024, la terre couvre 97 % des colonnes ou plus (le reste est sans doute la rivière de la forme). `bloodstudio-terrain jouer T384.rbxl - 'depart 150 0' 'attend marche'` : « il tombe », sans fin.

Conséquence : quand le sommet est dans la bande perdue, une fiche juste est refusée avec « un lieu n'est pas atteint ». Les onze formes, sans rien d'autre, graines 1 à 30, taille 384 : 143 refus sur 330 (vallee 28 sur 30, canyon 25, plateaux 24, montagnes 20).

Attendu : toute la carte, puisque l'aide dit « de 256 à 16384, par 128 ».

Piste : `studio/terrain/cubes.blood:90`, `Land.grid` prend `n / 64`, arrondi vers le bas, et `Land.column` refuse un bloc qui dépasse du bord. La moitié de la carte ne tombe alors pas sur un bord de bloc. Aucune épreuve n'essaie ces tailles.

### G2. chemins : le kit fait traverser un mur pour aller dans une pièce fermée

Carte :

```
spawn Depart -20 0.5 0 6 1 6
add Sol 0 -0.5 0 60 1 60
add Mur1 5 10 0 1 20 12
add Mur2 16 10 0 1 20 12
add Mur3 10.5 10 5.5 10 20 1
add Mur4 10.5 10 -5.5 10 20 1
```

- `studio chemins JEU` dit, avec raison : `jamais atteint : 11 0 -1, 64 studs², sur Carte/Sol`. Le robot aussi, pour un objet posé là.
- Dans le jeu, de `(-10, 0, 0)` à `(10, 0, 0)` : `Chemins.path` rend un seul point, `marche 10, 0, 0` ; `Chemins.reach` rend `true` ; `Chemins.far` rend 20. Un rayon à hauteur de poitrine touche `Mur1`. `Chemins.walk` rend `true`, personnage dans la pièce.

Même cause, autre effet : sur un plateau à 50 studs de haut (40 x 12, `angle 0 20 0`), `Chemins.path((0,50,0), (0,50,12))` finit par `marche 0, 50, 12`, six studs dans le vide. Qui suit un joueur en train de sauter marche hors du plateau.

Attendu : `reach` faux et `nil, "chemin"` ou `"sol"` ; sinon, le dernier point sur le sol.

Piste : `kits/chemins/code/server/Chemins.blood`, `ask` : le but est cherché jusqu'à 8 studs (`AWAY`), à travers les murs, puis `follow` met `to` tel quel comme dernier point. Les morceaux de sol que personne n'atteint sont retirés de la carte écrite (`studio/chemins/bake.blood`, `Net.useful`), donc le kit ne peut pas savoir que le but est dans l'un d'eux. Les 400 chemins de `twenty_tests` partent et arrivent toujours sur une cellule connue : ils ne le voient pas.

### G3. chemins : même jeu, deux cartes écrites selon la charge de l'ordinateur

Entrée : `studio world` puis `studio chemins`, avec « maille 1 » dans `chemins.txt`. Le jeu a 6 982 blocs, sous le budget de 8 000.

```
monde F24
graine 50182
taille 400
forme ile
relief 60
biomes automne
riviere
depart sud
lieu L0 ouest rayon 8
lieu L1 sud-est
chemin Depart L1
```

| Ordinateur | Code | Empreinte de `CheminsCarte*` |
| --- | --- | --- |
| au repos, deux fois | 0 | `0d36f9f9`, 2 504 polygones |
| quatre programmes en plus, deux fois | 0 | `384d09e7`, 2 428 polygones |

Dans la seconde, la mer est un sol : le script du monde qui la rend traversable n'a pas été lu. La première ligne dit bien « ! le jeu n'a pas pu être lancé », mais la carte est écrite et le code est 0. Sans « maille 1 », le même jeu est tantôt refusé (trop grand), tantôt accepté. `--verifie` change aussi de réponse d'une fois à l'autre : il peut accuser une carte à jour.

Piste : le témoin (`studio/chemins/place.blood`, `WITNESS`) lit et imprime tous les blocs en un seul pas. Le simulateur arrête un pas après trois secondes **d'horloge** (`studio/vm/live.blood:125` et `studio/vm/run.blood:826`, `Clock.now`), alors que `studio/robot/README.md` annonce trois secondes de processeur. Deux corrections, à faire toutes les deux : le témoin rend la main tous les quelques centaines de blocs ; un jeu qui n'a pas pu être lu n'écrit rien et sort en 2. La limite d'horloge touche aussi `studio play` et le robot ; ils n'ont pas été essayés sous charge ici.

### G4. terrain : l'arrivée et l'eau ne sont pas comparées au sol écrit

Base : `terrain X`, `taille 256`, `forme plaine`, `mer non`, `rivieres 0`, `depart 0 0`. Chaque ligne ajoutée donne `"ok":true`, `Depart` « a pied », et la place est écrite.

| Ligne ajoutée | `Depart` annoncé | Vrai sol |
| --- | --- | --- |
| `remplir Rock 0 20 0 40` | y 14,17 | 61,78 : on arrive sous 47 studs de roche ; 5,66 % de la terre à pied |
| `creuser 0 0 0 30` | y 14,17 | -29,7 : l'arrivée flotte 44 studs au-dessus d'un puits ; 3 % à pied |
| `eau 0 0 256 256 60` | y 14,17 | sous 46 studs d'eau ; `terre.colonnes` vaut 0 |
| `crete -200 60 -100 0 100 0` | y -114,24 | -34 : dans la roche |

Attendu : refus avec l'endroit, ou l'arrivée posée sur le sol qui est écrit.

Piste : `studio/terrain/prove.blood:79`, `Skin.reach` donne 1 à la première colonne sans regarder l'eau ; `studio/terrain/cli/main.blood`, `one`, compare des colonnes et jamais la hauteur de `start.y` ; `place_for` pose le départ à la hauteur d'avant les gestes.

### G5. chemins : aucun saut en diagonale ; deux dalles presque collées sont « jamais atteintes »

```
spawn Depart 0 20.5 0 6 1 6
add Dalle1 0 19.5 0 8 1 8
add Dalle2 8.1 19.5 8.1 8 1 8
add Dalle3 16.2 19.5 16.2 8 1 8
```

Il y a 0,14 stud entre les coins. Sortie : 0 saut, `jamais atteint … sur Carte/Dalle2`, puis `Dalle3`. Le robot atteint les deux. Les mêmes dalles en ligne droite, à quatre studs, ont leurs sauts.

Effet sur nos propres cartes : `studio world` prouve un `parcours` (`"au_saut":true`), et `studio chemins` dit plusieurs de ses blocs `Saut` « jamais atteint » (fiche : `graine 6`, `taille 200`, `forme plaine`, `relief 5`, `lieu L0 nord`, `parcours Depart L0`).

Piste : `studio/chemins/links.blood:93`, `links_of` ne regarde que tout droit devant chaque côté d'un polygone. Essayer aussi les biais aux coins. La part de 15 % gardée pour le doute (`leap_of`) joue peut-être aussi dans le cas du `parcours` : pas séparé.

## Important

### I1. chemins et robot : une échelle traverse un plafond plein

```
spawn Depart -12 0.5 0 6 1 6
add Sol 0 -0.5 0 40 1 40
add Etage 0 12.5 0 40 1 40
add Echelle 5 6.5 0 2 13 2
```

`Echelle` est changée en `TrussPart` par un script au début. Aucun trou dans `Etage`. `chemins` : `echelle 4.25, 13, -0.75`. Le robot atteint aussi un objet posé sur l'étage ; sans l'échelle, il ne l'atteint pas. Attendu : jamais atteint. Piste : `studio/chemins/links.blood:152`, `ladders` ne vérifie pas que la montée est libre ; `studio/robot/ground.blood`, `stands` garde `climb` quand l'échelle et la dalle se touchent.

### I2. chemins : `Chemins.ground` rend un point qui n'est pas sur le sol

Carte : `spawn Depart -28 0.5 -28 6 1 6`, `add Sol1 0 -0.5 0 64 1 64`, `add Echelle4 4.166 5 9.961 2 10 2` (un `TrussPart`), `add Tour5 -0.581 3 8.46 9.031 6 9.031`. `Chemins.ground((-10.461, 6, 10.175))` rend `(-7.65, 5.99, 13.2)` : 2,6 studs hors de la tour, à six studs de haut. Au pire vu : 7,8 studs à côté d'un mur, à huit studs de haut. Sur les cartes au hasard, 59 demandes sur 3 537 rendent un point dans le vide (46) ou dans un mur (13). Attendu : la place du sol la plus proche. Piste : `Chemins.blood:424`, `held` repousse trois fois contre des droites sans fin ; près d'un angle aigu, le point n'est toujours pas dans le polygone. Prendre le point le plus proche sur les côtés.

### I3. chemins : trop lent, trop lourd, ou refusé sur les cartes du studio

Seul sur la machine (4 cœurs), `--no-image` :

| Carte | Temps | Mémoire | Réponse |
| --- | --- | --- | --- |
| `world` vallee 400 | 13,5 à 14,0 s | 205 Mo | écrite |
| `world` ile 480 | 11,1 s | 211 Mo | écrite |
| `world` ile 400 (G3) | 16,7 s | 223 Mo | refusée |
| `world` plaine 480 | 12,5 s | 228 Mo | refusée |
| `world` grotte 400 | 12,6 s | 267 Mo | refusée |
| `terrain montagnes` 4 096 | 19,0 s | **3 275 Mo** | refusée |
| `terrain ile` 1 024, le mot seul | 4,5 s | 591 Mo | refusée |

Sur 21 mondes tirés au hasard, 3 sont refusés. Le conseil « écrire maille 1 » marche (8 à 11 s, 103 à 125 Mo) : l'outil pourrait le prendre seul, et le savoir avant d'avoir tout calculé. Piste : `studio/chemins/bake.blood`, `bake` refait tout pour chacune des huit tailles de carreaux.

### I4. chemins : pour une place `.rbxl`, le conseil ne peut pas être suivi

`studio terrain ile A.rbxl`, puis `studio chemins A.rbxl` : « écrire « maille 1 » dans chemins.txt ». Mais `studio/chemins/main.blood:116` donne toujours la fiche de base à une place : aucun `chemins.txt` n'est lu. La plus simple des îles de `terrain` ne peut donc pas être regardée. Attendu : une option `--maille`, ou un `chemins.txt` à côté de la place.

### I5. chemins : le fond de l'eau est un sol comme un autre

La place de G4 sous 60 studs d'eau : « depuis l'arrivée, 100 % du sol est atteint », sans un mot sur l'eau. `terrain` dit de la même place qu'il n'y a aucune terre. Attendu : le dire, ou compter l'eau profonde à part. L'eau n'est pas dans les limites écrites de `studio/chemins/README.md`.

### I6. world : une tour juste est refusée sans dire pourquoi

```
monde T
forme tour
lieu L1 sud haut modele Phare
lieu L2 sud-ouest
lieu L3 nord-est modele Etal
```

Code 2, `"ok":false`, ni `error`, ni `errors`, `notes` vide, `sol_accessible` 100. Seul indice : `"lieu":"L1","studs":-1.0`. Sans `modele Phare`, ou avec `modele Etal`, c'est juste. Deux tours au hasard sur dix. Les grands repères sont refusés ailleurs qu'au sommet avec une phrase ; `Phare` passe ce contrôle (`studio/world/read.blood:281`).

### I7. world : un `parcours` raté est refusé sans dire pourquoi

`monde F9`, `lieu L2 sud modele Phare`, `parcours Depart L2` : code 2, `"au_saut":false`, aucun texte. Aussi `graine 19772`, `depart nord`, `lieu L0 nord rive rayon 8`, `parcours Depart L0`. Cinq fiches sur 120. Quand la place manque, le même outil dit « les éloigner, ou en changer un » : il faut la même phrase ici, avec le bloc en cause. Piste : `studio/world/leaps.blood:199`, `leapt` sait à quel bloc il s'arrête et ne le garde pas.

### I8. world et chemins ne nomment pas les portes pareil

`lieu Mine nord` et `barriere Mine` : `world` écrit `Wall_Mine`. `chemins` ne connaît que `Porte_` : il dit la mine « jamais atteint » et la retire de sa carte, donc aucun chemin n'y mène, même une fois le mur ouvert par le jeu. Avec « porte Wall_ » dans `chemins.txt`, tout va bien. Piste : `studio/chemins/sheet.blood`, `plain_sheet` et `SHEET`. `CLAUDE.md` parle aussi de `Porte_Mine` là où `studio/world/README.md` dit `Wall_Mine`.

## Mineur

- **M1. Trois hauteurs de marche.** `chemins` monte 2,2 studs à pied, le simulateur 1,2 (`existing_physics.blood`, `STAIR`), le robot 1,05 puis il saute. Une marche de 1,3, 2 ou 2,2 : promise « marche » ; si quelque chose de penché est sur le chemin, `Chemins.walk` n'est pas arrivé après 12 secondes. Sans rien de penché, le simulateur ne regarde pas les murs et dit toujours oui : une partie ne prouve donc pas un chemin. Aucune mesure dans Roblox ne départage.
- **M2. Largeur d'un passage.** De 2 à 2,9 studs, le robot passe ; `chemins` refuse, sauf par chance selon la place du mur sur sa grille (2,5 : une fois sur six ; 2,9 : cinq sur six). À partir de 3, toujours oui. Le dire dans son README.
- **M3. Hauteur d'un saut.** `chemins` monte à 7 studs, le robot s'arrête entre 6,5 et 6,9 : un objet posé à 6,9 est « jamais atteint » pour lui, et Roblox annonce 7,2. Une pente de 70 degrés : le robot passe, `chemins` non (60).
- **M4. Plus de 60 portes.** Avec 70 blocs `Porte_N`, les dix derniers deviennent des murs, et leurs pièces sont « jamais atteint » sans que la limite soit dite (`studio/chemins/place.blood:132`).
- **M5. terrain : hauteurs sous -34.** `hauteurs pente.png -200` et `relief 20` : code 0, `"haut":[-40,20]`, `Depart` à y -76,03 dans la roche. Le fond est à -40 pour toujours (`cubes.blood:40`) ; le refuser ou le dire.
- **M6. terrain : la cause annoncée n'est pas la bonne.** `cli/main.blood:176` prend la première note comme erreur. `vallee --taille 256 --graine 24` : « 1 grottes sur 2 : il faut des versants plus hauts ou plus raides », alors que c'est `Sommet` qui n'est pas atteint. Et quand elle dit « un lieu n'est pas atteint », elle ne dit ni lequel, ni d'ajouter une ligne `chemin`. `canyon --graine 22` et `volcan` 256 demandent d'« éloigner les deux lieux » à qui n'en a écrit aucun.
- **M7. terrain : options mal lues.** `--graine abc` et `--graine -3` deviennent la graine 0, sans un mot (`cli/main.blood:51`). `creuser 9999999 0 0 10` : « 9999999 n'est pas un nombre ».

## Ce qui a tenu

- **Trajets de `chemins`** : 130 cartes au hasard (dix genres : marches, pentes, trous, couloirs, plafonds, échelles, blocs penchés, ponts l'un sur l'autre, ronds, mélange ; graines 0 à 7 et 100 à 104), 40 demandes chacune, 3 537 chemins trouvés, relus par un témoin écrit à part. Hors G2 et I2, aucun ne passe à travers un mur ni dans le vide. Ce que le témoin signale encore est un frôlement, ou lui-même quand le corps monte à moitié sur une marche sous un plafond bas ; les cas regardés un par un étaient tous de cette sorte, pas tous l'ont été.
- **Robot contre `chemins`** : 534 objets posés là où `chemins` mène, 1 seul « jamais atteint », et c'était un point de I2. Un objet témoin en l'air était bien refusé sur les cartes où il a été posé.
- **Terrain marché** : de l'arrivée à un lieu ou à un point au hasard dit « à pied », pas à pas, avec `terrain jouer` : 539 trajets, 5 bloqués (voir plus bas).
- **Mondes contre `chemins`** : 18 mondes au hasard, tous les lieux atteints, sauf ceux derrière une barrière (I8).
- **Mêmes octets** : `terrain ile` neuf fois, dont huit en même temps ; puis 24 fiches `world` et 24 fiches `terrain`, au repos, puis avec quatre programmes en plus et six à la fois : réponses, 78 places et images identiques.
- **Écrit puis relu** : le même terrain dans une place neuve, dans la place `.rbxlx` de CoinRush et dans un `.rbxlx` écrit à la main donne les mêmes mesures ; écrit deux fois, les mêmes octets ; CoinRush gagne une instance et rien d'autre.
- **Fiches au hasard** : 120 `world` et 280 `terrain`, aucune ne s'arrête sans réponse lisible, aucune ne dépasse 10 s. Les gestes faux, vides ou immenses sont refusés avec une phrase.
- **Temps** : `terrain` 4 096 studs 4,0 s et 37 Mo ; 8 192 studs 13,3 s et 139 Mo (9,1 s dans son README) ; un geste sur 4 096 studs 0,6 s ; `terrain cout` sur 4 096 studs 23,2 s ; le robot sur un monde de 400 studs 14,6 s et 456 Mo.

## Pas assez prouvé

- **Cinq blocages dans `terrain jouer`** sur un sol dit « à pied » : par exemple `-154.267 39.979 -142` (dunes, graine 19772, 768 studs, `falaises 100`). Le trajet est le mien, d'une colonne à l'autre ; `terrain` ne donne pas le sien. La règle de la preuve (4,05 studs d'une colonne à l'autre) et celle du corps (2,3 studs pour un stud) ne sont pas la même : à comparer par leurs auteurs.
- **Bord du monde** : on marche hors d'une carte de terrain et l'on tombe ; rien ne l'annonce. Voulu, peut-être.
- **La limite de trois secondes d'horloge** peut aussi changer le verdict de `studio play` ou du robot sur un ordinateur occupé. Lu, pas reproduit.

## Pas relu

- L'aspect : aucune image n'a été regardée.
- `studio world peindre`, `recevoir`, `--hauteurs`, `--plans`, `--planche`, et les mondes sur des blocs déjà là.
- `terrain` au-delà de 8 192 studs, `dessin`, `copier`, `plante`, les grottes vues de l'intérieur, `PhysicsGrid`, le format 3.
- `CheminsFoule`, plusieurs corps, les portes qui bougent pendant le jeu, `PathfindingLink` au-delà d'un cas, `places`.
- Le robot au-delà de « jamais atteint ». Il ne lit pas le terrain et le dit : rien n'y a été comparé.
- Les suites d'épreuves des quatre dossiers n'ont pas été relancées.
- Rien n'a été ouvert dans Roblox.

## Corrigé depuis, sur cette branche

- **I1, côté robot** : une échelle s'arrête sous une dalle sans trou, et se reprend depuis le dessus (`ground_tests.blood`). Côté `chemins` : pas fait ici.
- **I6** : sur un palier, `Phare` couvrait le milieu de son lieu ; il est reculé contre le rocher.
- **I7** : toute carte refusée par `world` a `error` et `corriger`. Les deux fiches citées plaçaient deux lieux qui se touchent.
- **I8** : `world` écrit `Porte_` ; une carte qui a déjà `Wall_` garde ce nom. Les kits `zones` et `console` lisent les deux. Un jeu fait par une fiche garde `Wall_`.
- **M1 à M3, côté robot et `world`** : les nombres du corps sont une fois dans `studio/scene/walker.blood`.
- **M3 était mal jugé** : le robot a raison avec 6,4 studs. Une place qui ne dit rien saute avec `JumpPower` 50, soit 6,37 studs ; 7,2 ne compte que si le jeu choisit `JumpHeight`. C'est `chemins` qui compte trop, avec 7.
