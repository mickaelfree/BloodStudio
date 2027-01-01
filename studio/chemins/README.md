# chemins : par où passer, calculé d'avance

```
studio chemins JEU                 écrit code/server/CheminsCarte.blood et une image
studio chemins JEU --verifie       sortie 2 si la carte du jeu a changé depuis
studio chemins JEU fiche           écrit chemins.txt : qui marche, portes, dangers
studio chemins JEU places coffre   les meilleures places : coffre, ennemi ou guet
studio chemins DOSSIER essai       vingt cartes, et la comparaison à PathfindingService
studio chemins PLACE.rbxl          regarde une place, sans rien écrire
```

Le jeu est lancé deux secondes dans une copie : murs cachés, blocs créés par un script, tout est pris comme un joueur le trouve. Ce qui bouge tout seul n'est pas un sol, et la réponse le dit. `--fixe` lit seulement le fichier. La lecture dans le jeu : [`kits/chemins`](../../kits/chemins/README.md).

Ce que la réponse dit : la part du sol atteinte depuis l'arrivée, ce qui n'est **jamais atteint**, et où l'on tombe **sans retour**. L'image, vue de dessus : bleu près de l'arrivée, jaune loin, rouge jamais atteint, orange sans retour, violet une porte, rayé un danger, traits blancs les sauts, bleus les chutes, verts les échelles. Un étage en dessous a la sienne.

`chemins.txt` : plusieurs `corps` (un géant a sa carte), `danger Lave 8` (y marcher coûte huit fois plus), `porte`, `ignore`, `maille` (0,5 stud), `carreau` (côté du plus grand polygone).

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
| chemin découpé en plusieurs images | non | une réponse tient dans une image | 1 950 instructions au pire |
| glisser le long des murs (`moveAlongSurface`) | oui | `CheminsFoule` | partie `Troupe` |
| point le plus proche, distance, atteignable | oui | `ground`, `far`, `reach` | parties `Portes`, `Marche` |
| point au hasard, rayon sur le sol, cercle | peu | manque ; `workspace:Raycast` sert déjà | – |
| foule (`DetourCrowd`) | oui | évitement simple, à droite, et tour de rôle dans un passage étroit, que l'original n'a pas | 40 sur 40 |
| obstacles posés en jeu (`TileCache`) | oui | portes seulement ; le reste va à `EnnemisChemins` | partie `Portes` |
| carte en morceaux chargés à part | plus tard | manque : une carte de 2 000 studs tient en 450 Ko | – |
| fichiers binaires, dessin de mise au point | non | un script, une image | – |

## Limites

- Plus de 8 400 polygones, ou plus de 1,2 million de signes : refusé, avec quoi écrire dans `chemins.txt`.
- Un jeu reçu (`src/`) est lu sans être lancé.
- Le contour d'un mur penché est simplifié d'un demi-stud au plus.
- Le terrain vient du lecteur de `studio/render` ; pas encore essayé sur un vrai terrain de Roblox.
- `places` note chaque endroit (loin, caché, haut) : une aide, pas un jugement.
