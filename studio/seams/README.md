# seams

Ce que nos images cachent et que Roblox montre. Un paquet sans programme : des blocs entrent, des faits sortent.

## Deux couleurs dans le même plan

Roblox montre l'une ou l'autre à chaque image : cela clignote quand la caméra bouge.

- `seams.seams(blocs)` : chaque endroit, avec les deux blocs, la face, le lieu et la surface visible. Blocs droits ou tournés. Ce qu'un autre bloc couvre ne compte pas, sauf s'il a `hides: false` (verre, barrière qui s'ouvrira).
- `seams.twins(blocs)` : toutes les paires, même cachées, même d'une seule couleur. C'est l'ancien calcul de `studio/world/faces.blood`, aux mêmes paires et dans le même ordre.
- Deux plans à moins de 0,015 stud comptent pour un. Cette limite n'a pas été confirmée dans Roblox.

`studio/game/apart.blood` s'en sert à la fin de `game.world` : la plus petite des deux faces sort de 0,04 à 0,12 stud. Ce que le jeu cherche par son nom garde sa taille. `game.flickers(fichiers)` dit ce qui reste.

## Ce qu'un modèle perd en blocs

`seams.lost(obj, blocs, echelle)` compare l'OBJ de Sculta et les blocs qu'on en a faits : ouvertures bouchées, pièces avalées, contour (face, côté, dessus), volume. `faults()` le dit en clair.

Les 118 modèles d'`assets/originaux/modeles`, le 1er janvier 2027 : aucune ouverture bouchée, aucune pièce perdue, six fautifs.

| Modèle | Défaut |
| --- | --- |
| Soucoupe | contour du dessus juste à 65 % : le bord du disque disparaît, ses feux flottent |
| ArcChasse | contour de face juste à 77 % |
| Parasol | contour du dessus juste à 81 % |
| Satellite | contour du dessus juste à 83 % |
| Barque | volume 120 % |
| Parchemin | volume 117 % |

Limites : la mesure a 64 cases sur le plus long côté ; une ouverture de moins de 4 cases (un seizième du modèle) n'est pas vue. Une ouverture est de l'air avec le modèle des deux côtés.

## À brancher

`brancher.patch` contient les appels dans les dossiers que cette tâche ne possède pas. D'abord, dans `studio/workspace.blood`, écrire `"seams", ` avant `"forge"` : rien ne se vérifie sans cela. Puis `git apply studio/seams/brancher.patch`, et supprimer ce fichier et cette partie.

| Où | Ce que cela fait |
| --- | --- |
| `studio/world` | `twin_faces` appelle `seams.twins` : un seul calcul |
| `studio/theme`, `studio/variant` | `game.apart` quand la carte est refaite |
| `studio/forge` | `studio build` et `check` donnent `lost`, la liste de ce que les modèles perdent ; le jeu se construit quand même |
| `studio/judge` | `studio note` le dit dans « à regarder », sans point perdu ; les blocs tournés n'y sont pas comptés |

`brancher-robot.patch` est à part : le robot dit alors `clignote`, « à regarder », blocs tournés compris. Ses épreuves demandent qu'un jeu sain n'ait aucun défaut, et cinq échouent : leurs jeux clignotent vraiment, CoinRush à 7 endroits (le feuillage de `Tree`). Ne l'appliquer qu'avec ces jeux corrigés.
