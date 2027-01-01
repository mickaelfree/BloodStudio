# Tuiles : bâtir au carreau

Peindre un donjon, une ville, une côte ou une maison au carreau. Les murs, les coins, les portes, les escaliers et les toits se choisissent seuls. Ou décrire la carte en une ligne et la laisser s'inventer. Dans les deux cas, un corps la parcourt avant qu'elle soit écrite.

```sh
bash tools/build-tools.sh tuiles
build/studio tuiles                              # l'aide et un exemple
build/studio tuiles FICHE.tuiles --plan          # essaie, prouve, pèse ; la carte en lettres
build/studio tuiles FICHE.tuiles games/JEU       # écrit maps/NOM.scene, garde la fiche dans tuiles/
build/studio tuiles games/JEU                    # refait les cartes depuis tuiles/*.tuiles
build/studio tuiles peint games/JEU/tuiles/NOM.tuiles 'peindre route 2 3 9 3' 'porte 4 2 sud'
```

```
tuiles Auberge
jeu ville
taille 12 11 4
remplir rue 0 4 11 5
remplir jardin 0 6 11 10
salle maison 2 1 4 3 etages 3 nom Salle
toit toit Salle
porte 3 3 sud
escalier 2 2 nord
escalier 4 2 sud etage 1
copie 2 1 4 3 vers 7 6 tourne 2
```

`x` va vers l'est, `z` vers le sud, à partir de 0 ; l'étage 0 est en bas. Un toit, un mur ou un angle ne se dessine jamais à la main. `studio tuiles mots` donne chaque mot avec une ligne juste ; chaque mot existe aussi en anglais. Cinq fiches : `exemples/`.

## Inventer

```
graine 7
regle portes                     # jamais deux portes face à face
regle chemin Entree Sortie 12    # douze carreaux au moins entre les deux
genere donjon salles 6 cote 3 5 boucles 2 etages 2
```

| Ligne | Ce qu'elle fait |
| --- | --- |
| `genere donjon [X0 Z0 X1 Z1] salles N cote MIN MAX boucles N etages N` | des salles qui ne se touchent pas, toutes reliées, un escalier par étage |
| `genere ville … etages N jardins %` | rues, maisons à escaliers, étages fermés là où il n'y a pas la place, une place, des jardins |
| `genere nature … eau % bois % buttes N` | étangs et rives, bois, buttes avec leur escalier, chemins et ponts |
| `onde X0 Z0 X1 Z1 comme EXEMPLE 3` | remplit comme un petit dessin en lettres : chaque carré de 3 carreaux se trouve dans le dessin |
| `onde X0 Z0 X1 Z1 avec herbe,rive,eau` | remplit d'après ce que chaque terrain peut toucher |
| `relie` | un chemin et des ponts vers chaque terre où l'on n'arrive pas |

Ce qui est déjà peint reste ; l'invention remplit autour. `libre 2 2 9 9` rend une surface à inventer. Quand une règle ne tient pas, la carte est retirée avec une autre chance, 200 fois au plus, puis la réponse dit laquelle. Toute carte inventée a les lieux `Entree` et `Sortie`, et ses salles `S1`…, maisons `M1`… ou sommets.

- `--graines 100` essaie cent graines et donne les plus longues.
- `--fige SORTIE.tuiles` : la carte inventée devient un dessin en lettres et des lignes, à retoucher à la main ; elle redonne la même carte, octet pour octet.

## La preuve

- **À pied** : un corps de deux studs, sans sauter, va de l'arrivée à chaque carreau où l'on marche, sur les blocs écrits. Un bloc penché ou rond compte comme la boîte autour de lui. L'eau ne compte pas comme un passage, même si l'on peut y marcher.
- Un objet posé par chance qui bouche un passage est retiré (`decors_retires`). Un mur, jamais.
- Une carte qui échoue n'est pas écrite. `peint` refuse un trait après lequel on ne passe plus partout.
- Un fichier de carte changé à la main n'est jamais réécrit : il est nommé dans `gardes`.

## Le poids

Les blocs qui se ressemblent et se touchent par une face entière n'en font qu'un. `telephone` compare à 5 000 blocs, la limite de `studio note`.

| Exemple | Carreaux | Blocs avant | Blocs | Temps |
| --- | --- | --- | --- | --- |
| `donjon` | 247 | 2 232 | 910 | 0,03 s |
| `nature` | 430 | 3 300 | 1 100 | 0,03 s |
| `auberge` | 186 | 1 600 | 1 100 | 0,02 s |
| `ville` | 543 | 6 800 | 4 500 | 0,06 s |

Une ville de 18 carreaux prend déjà 90 % de ce qu'un téléphone dessine : une fenêtre et ses volets pèsent une dizaine de blocs.

## Un jeu de carreaux

`studio tuiles jeux ville > mien.carreaux` donne le nôtre à changer ; `jeu mien` le prend, à côté de la fiche.

```
carreaux mien
pas 12 12                # côté d'un carreau, hauteur d'un étage
couleur mur E8C39E EBC9C0   # plusieurs : une par salle
terrain maison m         # un nom, et sa lettre dans un dessin
  sert maison            # son rôle quand la carte s'invente
  mur                    # on ne sort que par une porte
  salles                 # deux salles côte à côte ne se mêlent pas
  fond
    Plancher 0 0.5 0 12 1 12 B98B5E WoodPlanks
  bord
    Facade 0 6.5 -5.5 12 11 1 mur SmoothPlastic
```

Un bloc : nom, place, taille, couleur, matière, puis `pente coin boule cylindre tourne 1 angle 0 90 0 clair 0.4`. Un bord se dessine au nord, un angle au nord-est ; le reste se tourne seul.

| Morceau | Quand |
| --- | --- |
| `fond` | toujours |
| `lien`, `bord`, `porte` | de ce côté le terrain continue, s'arrête, ou a une porte |
| `coin`, `file`, `creux`, `plein` | à l'angle : rien ne continue ; le bord passe tout droit ; les deux côtés continuent sans l'angle ; tout continue |
| `escalier`, `trou` | la montée, et l'ouverture au-dessus ; `marches` fait les marches |
| `toiture 9 Tuiles rouge Brick` | des pans qui se rejoignent, quelle que soit la forme |

Conditions : `contre eau`, `contre vide`, `haut`, `bas`, `etroit`, `calme` (sans porte), `un 4 1` (un sur quatre). La plus précise gagne ; `aussi` s'ajoute.

**Avec des modèles entiers**, ceux de `studio objets` par exemple :

```sh
build/studio objets FICHE.objets kit
build/studio tuiles devine kit > kit/rues.carreaux     # les terrains, la taille, le sol
build/studio tuiles bords kit/rues.carreaux            # quel bord touche quel bord
```

Chaque bord est coupé et comparé : mêmes formes et matières, teintes voisines, ils se raccordent. À corriger à la main : `bout TUILE COTE`, `suite TUILE COTE`, `colle A est B ouest`, `jamais A est B ouest`. Un carreau sans modèle qui aille est nommé dans `sans_modele`.

## Ailleurs dans le studio

- **Un monde** : `studio tuiles FICHE JEU --modele` écrit `models/NOM.scene`, et `lieu Hameau centre modele NOM` le pose dans une carte de `studio world`. Aucun correctif n'est nécessaire.
- **Une pièce** : `piece Coffre 3 3 1 gain=20` écrit une pose dans `maps/NOMPieces.pieces` ; `pose Statue 3 3` met un modèle de `models/`.
- **La fenêtre** : `correctifs/desk.patch` ajoute la page Carte au carreau (Plus, ou Ctrl K « carreau »). `correctifs/forge.patch` fait connaître `studio tuiles` à `studio` ; sans lui, `build/bloodstudio-tuiles` répond pareil. Depuis la racine : `git apply studio/tuiles/correctifs/*.patch`. À enlever une fois appliqués.

## Comparé à Godot et à l'effondrement de fonction d'onde

Lu : Godot (MIT) à `b729a56c`, `modules/gridmap/` et `modules/tilemap/tile_map_layer.cpp` ; WaveFunctionCollapse (Maxim Gumin, MIT) à `de7d22e7`, `Model.cs`. Les idées sont reprises, le code est écrit ici.

| L'original sait | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| `GridMap` : mettre n'importe quel modèle dans une case, tourné | oui | `pose`, `piece` | `run_tests`, `every wrong line` |
| `GridMap` : 24 orientations | non : un sol et des murs se tiennent droits ; quatre quarts suffisent | quarts de tour | |
| `GridMap` : étages, peindre, effacer, remplir | oui | `etage`, `peindre`, `gomme`, `remplir` | `strokes of the brush` |
| `GridMap` : choisir, déplacer, doubler, coller tourné | oui | `copie … tourne`, avec portes et escaliers | `a house by hand` |
| `GridMap` : cuire en un maillage par octant | oui, en blocs | fusion | `fewer blocks, the same shape` |
| `GridMap` : collisions et navigation | la navigation : Roblox la calcule | le parcours à pied | `hundred`, `the robot of the studio` |
| `TileMap` : terrains par côtés et angles, jusqu'à 47 formes | oui | cinq morceaux les font toutes | `strokes of the brush` |
| `TileMap` : terrain en chemin, relié seulement dans l'ordre du trait | non : une route qui se touche se rejoint | | |
| `TileMap` : la tuile la plus proche quand aucune ne va | oui | pareil, et c'est dit | `models join` |
| `TileMap` : tuiles tirées au hasard avec un poids | oui | `un N`, poids des tuiles | |
| `TileMap` : motifs à coller | oui | `copie` | `a house by hand` |
| `TileMap` : isométrique, hexagones, animations, calques physiques | non : 2D | | |
| `TileMap` : retournée en miroir | en partie : un bord asymétrique garde son sens | | |
| Effondrement : tuiles avec voisins permis | oui | `onde … avec`, modèles | `a map like a small drawing` |
| Effondrement : motifs qui se recouvrent, depuis un exemple | oui | `onde … comme` | même test |
| Effondrement : s'arrête en cas d'impasse | nous revenons en arrière | `wave.blood` | `three colours` |
| Effondrement : périodique | non : une carte a un bord | | |
| Rien ne dit si la carte se finit | | règles et parcours à pied, 300 graines | `hundred` |
| Deviner les raccords depuis les modèles | oui ; l'un et l'autre les font écrire | `devine`, `bords` | `the models of the studio join` |

## Ce qui manque

- `etages` ne change rien aux modèles entiers : d'un étage à l'autre, rien ne vérifie qu'ils se portent.
- Un terrain de modèles ne s'invente pas seul en réseau : il se peint, puis ses pièces se choisissent.
- Les pièces (`piece`) ne sont pas dans la preuve à pied ; les modèles posés y sont.
- Dans la nature, tout est à angle droit ou coupé à 45°. Une côte douce : `studio world`.
- Un donjon n'a pas de plafond à son dernier étage.
- L'eau est un bloc où l'on peut marcher, les pieds mouillés.
- Rien n'a été ouvert dans Roblox Studio.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `sheet.blood` `board.blood` | la fiche ; ce qui est peint |
| `set.blood` `sets.blood` | un jeu de carreaux et ses morceaux ; les trois nôtres |
| `edges.blood` `wave.blood` | les bords des modèles ; le choix qui s'accorde avec ses voisins |
| `rooms.blood` `town.blood` `wild.blood` `like.blood` | inventer |
| `draw.blood` `walk.blood` `whole.blood` | les blocs et leur fusion ; la preuve ; les fichiers |
| `cli/` | la commande |

GPL-3.0-only.
