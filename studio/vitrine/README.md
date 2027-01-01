# vitrine : l'icône et les miniatures d'un jeu

```sh
studio vitrine JEU                               # build/vitrine : Icone.png, Miniature1 à 4, Planche.png
studio vitrine JEU --texte coup "CASSE LA MINE"  # d'autres mots pour une promesse, trois au plus
studio vitrine JEU --style glace --sans-texte
studio vitrine JEU --vers DOSSIER
studio vitrine JEU --recette images/Icon.photo --vers IMAGE.png    # une seule image, sans mots, pour studio make
```

Les parties de `play/` sont rejouées avec les vrais scripts, la caméra et le corps de [`studio/film`](../film/README.md). **Rien n'est envoyé.** Roblox compare lui-même les miniatures d'un jeu publié ; ce calcul n'est pas refait ici.

![À gauche les quatre miniatures, à droite l'icône et l'ancienne miniature ; en bas, la taille d'un téléphone](avant-apres.png)

## Ce qu'on fait vraiment

Le genre du jeu (la ligne `genre` de la fiche, sinon ses kits) décide des promesses permises et de leur ordre : jamais « NE TOMBE PAS » pour un bûcheron (`tool.blood`, `promises_of`). Les mots disent le geste : COUPE DU BOIS, CASSE LA ROCHE, RÉCOLTE TOUT, BATS-LES TOUS. Il tient son outil : celui que le jeu lui donne, sinon celui que nomme la boutique ou la fiche (hache, pioche, épée, marteau, bâton), sinon celui qui va avec ce qu'il frappe. Cet outil est à nous, comme le personnage.

Chaque promesse a sa tenue, et une bouche ronde quand il manque de tomber. Sa peau, ses habits et son outil sont remis sous une lumière blanche : le vert d'une forêt ne le teint plus.

## Quatre promesses différentes

| Promesse | L'instant | Les mots |
| --- | --- | --- |
| `boss` | un coup sur une grande chose nommée boss, roi, géant… | BATS LE BOSS |
| `danger` | un saut à moins de neuf studs de ce qui tue | PRESQUE RATÉ ! |
| `coup` | un coup sur ce que la partie clique | le geste ci-dessus ; FRAPPE FORT sur une caisse, À TOI ! sur ce que rien ne nomme |
| `foule` | deux ennemis ou plus autour de lui : ce que la partie clique et qui se déplace, et les autres du même nom | SURVIS ! |
| `vide` | le haut d'un saut, au-dessus d'un trou si possible | NE TOMBE PAS, SAUTE ! |
| `construire` | ce qu'un bouton du sol vient de faire apparaître | CONSTRUIS TOUT |
| `familier` | l'animal qui le suit | ADOPTE-LES TOUS |
| `gain` | une pièce ou un coffre | RAMASSE TOUT |
| `arrivee` | debout sur une étape ou une arrivée | VA AU BOUT |
| `vitesse` | il court à plus de 20 studs par seconde | PLUS VITE ! |
| `amis` | deux joueurs côte à côte | JOUEZ ENSEMBLE |
| `lieu` | il court là où il y a le plus à voir | VIENS EXPLORER |

`studio make` prend l'icône et la première miniature d'ici pour `Icon.png` et `Thumbnail.png`, sauf si l'auteur a changé `images/*.photo`.

Un jeu qui n'a pas quatre promesses à tenir reçoit moins d'images : `"ok":false`, sortie 2, et `manque` dit quoi ajouter à `play/`. Les mots sont en anglais quand la fiche n'a pas `langue francais`.

Ce qui flotte par-dessus tout n'est pas dessiné : noms, main du tutoriel, contour visible à travers les murs. Ils cachaient un visage noté 100. La mesure porte donc sur toute l'image.

## L'image d'une recette

`--recette` lit `kind`, `play` et `at` dans `images/NOM.photo` et choisit la caméra comme ci-dessus : d'abord près de cet instant, puis dans toute la partie, puis dans les autres. `yaw`, `pitch` et `distance` ne servent plus : ils cadraient toute la carte, mer comprise. Le titre et les effets restent à qui a demandé l'image. Aucune image nette : `"ok":false` et la raison.

## Jugées à la taille d'un téléphone

Cinq caméras sont essayées en petit à chaque instant, avec le joueur et sans lui : la différence est ce que l'on voit de lui. La meilleure est refaite en 1920 x 1080 (icône : 512 x 512) une fois qu'elle a gagné, car une grande coûte autant que vingt petites ; au-delà de 30 s dans une partie, elle est faite tout de suite, ce qui coûte moins que de la rejouer. Puis elle est relue en 192 x 108, mots compris. Une image est refusée avec sa raison (`refusees`) si :

- le joueur est trop petit, ou caché à plus d'un tiers ;
- ses couleurs sont trop près de celles du fond, ou il est trop sombre ;
- le fond est trop chargé ;
- les mots couvrent plus de 12 % de lui ;
- sa tête est coupée par le bord, couverte par une feuille, par son propre outil ou par les mots (`tete`) ;
- sa peau a pris la couleur du décor (`peau`, mesurée sur ses bras, loin des points qui ont servi à la corriger) ;
- elle ressemble à une image déjà gardée ;
- sur l'icône, ses yeux et sa bouche ne se voient pas tous, ou quelqu'un passe devant sa poitrine.

La carte derrière lui est adoucie, lui et ce qu'il touche restent nets. `telephone` donne les mesures, `grandes` le nombre de grandes images dessinées.

## Dans `studio make`

L'icône, les miniatures, les recettes, les sons et les films ne sont refaits que si ce qu'ils montrent a changé. `build/garde/medias` garde pour chacun l'empreinte de sa recette, du jeu construit, des parties qu'il a regardées, des programmes du studio et des images Roblox reçues.

- Un fichier effacé ou changé à la main revient. Une recette retirée emporte ses fichiers. Un `make` tué ne laisse rien de faux. Deux à la fois : le second attend.
- `--liste` dit ce qui serait refait, sans rien faire ; `--tout` refait tout ; `--suivi` donne d'abord une ligne avec le jeu et ses parties. La réponse dit `redone`, et `spent` en millisecondes.
- Le jeu construit compte en entier : changer un écran refait aussi l'icône, même si elle ne le montre pas.
- Une police d'emoji ajoutée à la machine n'est pas vue : `--tout`.
- Les films prennent la moitié des cœurs, les images l'autre (`STUDIO_COEURS`).

Mesuré sur quatre cœurs, l'ancien et le nouveau l'un après l'autre, 1er janvier 2027 :

| | avant | maintenant |
| --- | --- | --- |
| `make` d'un jeu neuf (`studio new`) | 77 à 82 s, 243 s de processeur | 26 s, 89 s de processeur |
| encore `make`, rien n'a changé | le même temps | 0,16 s |
| `make` de SkyJump, fait par sa fiche | non mesuré | 47 s |
| `studio vitrine` seule, SkyJump | 26 s | 20 s |

Le code est dans `studio/forge/media.blood`, les épreuves dans `studio/forge/media_tests.blood`.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `moments.blood` | les instants de chaque partie, et leur promesse |
| `frame.blood` | les caméras possibles, et la place laissée aux mots |
| `tool.blood` | les promesses de chaque genre, les mots du geste, l'outil en main |
| `draw.blood` | rejouer, essayer, garder la meilleure |
| `picture.blood`, `look.blood` | adoucir le fond ; mesurer et refuser |
| `sheet.blood`, `main.blood` | la planche ; la commande |
| `vitrine_tests.blood` | le vrai programme sur deux jeux, deux fois les mêmes octets |

## Limites

- Les seuils viennent de ces sept jeux regardés à l'œil, pas de vrais joueurs. Personne ne sait encore quelle image fait cliquer.
- Le personnage est le nôtre : un `StarterCharacter`, un chapeau ou un véhicule ne sont pas montrés. Quand la partie le laisse immobile, c'est nous qui le faisons saluer ou sauter de joie.
- `boss`, `familier` et `construire` se reconnaissent surtout au nom (`Boss`, `Pet…`, `Bouton…`) : un jeu qui nomme autrement les perd.
- Un objet plus grand que l'image n'y est pas en entier.
