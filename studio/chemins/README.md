# chemins : par où passer, calculé d'avance

```
studio chemins JEU                 écrit code/server/CheminsCarte.blood et une image
studio chemins JEU --verifie       sortie 2 si la carte du jeu a changé depuis
studio chemins JEU fiche           écrit chemins.txt : qui marche, portes, dangers
studio chemins JEU places coffre   les meilleures places : coffre, ennemi ou guet
studio chemins DOSSIER essai       vingt cartes, et la comparaison à PathfindingService
studio chemins JEU --avant         refait la carte si elle est vieille, sinon ne dit rien ; `studio make` le fait seul
studio chemins PLACE.rbxl          regarde une place, sans rien écrire
      --maille 1                   des cellules de 1 stud, pour une très grande carte
```

Le jeu est lancé deux secondes dans une copie : murs cachés, blocs créés par un script, tout est pris comme un joueur le trouve. Ce qui bouge tout seul n'est pas un sol, et la réponse le dit. `--fixe` lit seulement le fichier. Si le jeu ne peut pas être lancé, rien n'est écrit : sortie 2, `"ok":false` et pourquoi. Un ordinateur occupé rend la réponse plus lente, jamais différente. La lecture dans le jeu : [`kits/chemins`](../../kits/chemins/README.md).

Ce que la réponse dit : la part du sol atteinte depuis l'arrivée, ce qui n'est **jamais atteint**, et où l'on tombe **sans retour**. L'image, vue de dessus : bleu près de l'arrivée, jaune loin, rouge jamais atteint, orange sans retour, violet une porte, rayé un danger, traits blancs les sauts, bleus les chutes, verts les échelles. Un étage en dessous a la sienne. Elle dit aussi la part du sol qui est sous l'eau, et les portes au-delà de 60, prises pour des murs.

Portes : les blocs `Porte_…`. Dans un jeu plus ancien, `Wall_NOM` en est une aussi quand `barriere NOM` est dans `monde.world`, ou quand NOM est une zone de `ZonesSettings` ; un autre `Wall_` est un mur. Une porte ouverte quand le jeu commence reste une porte.

`chemins.txt` : plusieurs `corps` (un géant a sa carte), `danger Lave 8` (y marcher coûte huit fois plus), `porte`, `ignore`, `maille` (0,5 stud ; 1, puis 2, puis 4 tout seul quand la carte est trop grande et que rien n'est écrit ; un grand terrain lisse, fait de cubes de 4 studs, commence à 2 ou à 4), `carreau` (côté du plus grand polygone).

## Comment

1. `place.blood` : les solides de la place, ou du jeu lancé. Blocs, coins, boules, cylindres tournés ; maillages et unions dont la forme est sur l'ordinateur, sinon leur boîte ; terrain de Roblox.
2. `field.blood` : des colonnes de 0,5 stud ; on garde ce qui est assez plat et assez haut, puis on retire la largeur du corps le long des murs. Au bord du vide, une cellule ; une poutre reste.
3. `mesh.blood` : peu de polygones, qui se touchent par des côtés entiers.
4. `links.blood`, `gates.blood` : sauts, chutes, échelles, passages étroits, essayés contre les murs.
5. `routes.blood` : de chaque polygone vers chaque autre, le premier pas. `data.blood` l'écrit en texte compact.

| Jeu du dépôt | polygones | taille | temps, essai compris |
| --- | --- | --- | --- |
| `CoinRush` | 71 | 4 Ko | 0,3 s |
| `HorlogeFolle` | 465 | 30 Ko | 2,5 s |
| `DernierPhare` | 849 | 150 Ko | 2,7 s |
| `ForgeDesAbysses` | 1 799 | 150 Ko | 2,9 s |
| `GlisseAurore` (2 000 studs) | 2 916 | 450 Ko | 7 s |
| `studio world`, île de 400 studs, 6 132 blocs | 2 158 | 925 Ko | 5,5 s, 136 Mo |
| la même en vallée | 2 231 | 953 Ko | 5,8 s, 139 Mo |
| plaine de 480 studs | 2 764 | 1 418 Ko | 6,6 s, 169 Mo |
| grotte de 400 studs, cellules de 1 stud | 2 854 | 1 156 Ko | 11 s, 189 Mo |

| `studio terrain` (le fichier seul) | polygones | taille | temps |
| --- | --- | --- | --- |
| île de 1 024 studs, cellules de 4 studs | 1 858 | 1 214 Ko | 14 s, 209 Mo |
| vallée de 1 024 studs, cellules de 4 studs | 3 187 | 1 976 Ko | 27 s, 389 Mo |
| plaine de 2 048 studs, cellules de 4 studs | 834 | 717 Ko | 1,9 s, 429 Mo |
| montagnes de 2 048 studs | 10 165 | refusée | 2,2 s, 748 Mo |
| montagnes de 4 096 studs | – | refusée avant tout calcul | 0,3 s, 70 Mo |

## Une carte trop vieille

`studio make` compare les fichiers du jeu (et cette commande) à ceux de la dernière fois, gardés dans `build/chemins/sources`. Rien n'a changé : rien n'est lancé. Sinon la carte est refaite, et c'est dit à côté de la réponse. Un jeu sans carte n'en reçoit pas. Si la carte ne peut pas être refaite, l'ancienne reste et la raison est dite. Un kit plus vieux que la carte est nommé, avec la commande qui le met à jour ; le kit, lui, ne lit jamais une carte d'une autre écriture.

## Recast et Detour, ligne par ligne

Lus à `b4acaf06` (zlib) ; `field.blood` et `mesh.blood` en sont adaptés, leurs auteurs sont dans l'entête.

| Ce que l'original sait faire | Utile à Roblox ? | Chez nous | Preuve |
| --- | --- | --- | --- |
| triangles → colonnes, pente, marche, hauteur, largeur | oui | fait, plus les pleins | `field_tests`, `tool_tests` (peau fermée = bloc) |
| zones chères (`rcMarkConvexPolyArea`) | oui | `danger`, `PathfindingModifier` | lu, prix dans `routes` ; **aucune épreuve propre** |
| régions, contours, polygones | oui | fait ; régions par carreaux, sans trou à recoudre | polygones = cellules, exactement (`mesh_tests`) |
| partage *watershed* et couches | non | les carreaux font aussi peu de polygones | – |
| maillage de détail des hauteurs | peu | la hauteur d'un coin est juste, entre deux c'est une pente ; un rayon donne le pied exact | – |
| liens hors du sol | oui | trouvés seuls : saut, chute, échelle ; et `PathfindingLink` | `links_tests` |
| recherche A* et chemin tendu | oui | aucune recherche : premier pas écrit d'avance, puis chemin tendu | 400 chemins, `twenty_tests` |
| chemin découpé en plusieurs images | non | une réponse tient dans une image | 2 030 instructions au pire |
| glisser le long des murs (`moveAlongSurface`) | oui | `CheminsFoule` | partie `Troupe` |
| point le plus proche, distance, atteignable | oui | `ground`, `far`, `reach` | parties `Portes`, `Marche` |
| point au hasard, rayon sur le sol, cercle | peu | manque ; `workspace:Raycast` sert déjà | – |
| foule (`DetourCrowd`) | oui | évitement simple, à droite, et tour de rôle dans un passage étroit, que l'original n'a pas | 40 sur 40 |
| obstacles posés en jeu (`TileCache`) | oui | portes seulement ; le reste va à `EnnemisChemins` | partie `Portes` |
| carte en morceaux chargés à part | plus tard | manque : une carte de 2 000 studs tient en 450 Ko | – |
| fichiers binaires, dessin de mise au point | non | un script, une image | – |

## Limites

- Un terrain lisse de plus de 256 blocs de 128 studs (2 048 sur 2 048) : refusé tout de suite.
- Plus de 8 400 polygones, ou plus de 3 millions de signes avec des cellules de 4 studs (1,5 million avec de plus petites) : refusé, avec quoi écrire dans `chemins.txt`.
- Un jeu reçu (`src/`) est lu sans être lancé.
- Une grande carte a de plus grands polygones, et quelques détours : avec des carreaux de 32 studs, 2 % de trop en moyenne sur les vingt cartes, et une fois sur 380 un trajet de 13 studs en fait 50. `carreau 16` dans `chemins.txt` les raccourcit.
- Un passage est sûr à partir de 3 studs. De 2 à 2,9, il est le plus souvent refusé, selon sa place sur la grille.
- Le corps d'un joueur est celui de `studio/scene/walker.blood`, comme pour le robot et `studio world` : marche 1,2, saut 6,4, largeur 2. Seule la longueur d'un saut diffère : ici 15 % de moins que le calcul, par prudence. Rien n'a été mesuré dans Roblox.
- Avec des cellules de 2 ou 4 studs, un escalier raide se monte en sautant, et un passage étroit est souvent refusé. La réponse dit la taille prise.
- Le contour d'un mur penché est simplifié d'un demi-stud au plus.
- Le terrain vient du lecteur de `studio/render` ; pas encore essayé sur un vrai terrain de Roblox.
- `places` note chaque endroit (loin, caché, haut) : une aide, pas un jugement.
