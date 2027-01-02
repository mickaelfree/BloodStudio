# Kit `ennemis`

Ce que disent les réglages : `kit.txt`. Ce que peut appeler un script : le début de `code/server/Ennemis.blood`.

## Ce que coûte un combat

Vingt ennemis habillés par le kit `heros` (cinq `nuageon`, cinq `ronceau`, dix `scarabee`), quatre joueurs, douze attaques dessinées en même temps. En instructions pour une image, au milieu de la partie ; un téléphone en tiendrait environ 200 000, c'est une supposition de `studio/vm`.

| Sur un téléphone | Avant | Après |
| --- | --- | --- |
| dessiner les corps (`Corps.draw`), de près | 16 800 | 3 300 |
| toute la boucle des ennemis, de près | 19 000 | 6 000 |
| la même, vue à 110 studs | 19 000 | 3 500 |
| la même, derrière la caméra | 21 500 | 2 900 |
| l'image la plus lourde de la boucle, de près | 37 300 | 18 700 |

| Sur le serveur | Avant | Après |
| --- | --- | --- |
| un coup d'une attaque, au plus | 3 700 | 5 000 |

Le coup coûte plus cher parce qu'il regarde maintenant s'il y a un mur.

Refaire la mesure : un jeu avec les kits de `kits/tests/ennemis/kits` et les fichiers de `kits/tests/ennemis`, puis `studio play JEU --count` ; parties `Foule`, `FouleDos`, `FouleLoin`. Les quatre écrans sont comptés ensemble : diviser par quatre. Un joueur ne lance qu'une attaque à la fois : quatre des douze sont lancées pour de vrai, les huit autres seulement montrées aux écrans.

## Trouver le chemin

Un ennemi va tout droit tant que rien n'est devant lui. Dès qu'un mur le sépare du joueur, ou que le joueur est à un autre étage, il demande le chemin à `EnnemisChemins` ; en attendant la réponse, il longe le mur.

Le sol est découpé en cases de deux studs, lues seulement là où l'on cherche, et gardées pour tous. Une recherche part du joueur et sert à tous ceux qui le poursuivent. Elle avance de quelques cases par tour, moins quand les ennemis ont beaucoup à faire.

- Une porte qui s'ouvre, un mur qui tombe, bouge ou arrive : ses cases sont relues et la recherche refaite, une fois par seconde au plus. Une pièce qui n'est pas ancrée est regardée à nouveau après trois secondes.
- Il monte et descend une marche de 2,2 studs, une planche ou une rampe jusqu'à 45° environ.
- Il ne saute d'un rebord que s'il fait moins de 6 studs et que le détour dépasse 60 studs. Plus haut, jamais.
- Un ennemi sur deux évite la porte où vont les autres, s'il y en a une à portée.
- La barrière d'une zone du kit `zones` l'arrête toujours, même quand un joueur a ouvert la zone : pour le serveur, elle reste pleine.

**Avec le kit `chemins`**, et une fois `studio chemins JEU` lancé, les chemins de la carte sont lus au lieu d'être cherchés. Rien à régler : sans ce kit, ou pour un endroit qu'il ne connaît pas (un mur fait pendant le jeu), la recherche ci-dessus sert. Dans `chemins.txt`, `corps ennemi largeur 2 saut 0 chute 6` dit ce qu'un ennemi sait faire ; sans cette ligne, c'est le premier corps.

| Douze ennemis à travers un passage d'un seul corps | recherche | `chemins` |
| --- | --- | --- |
| tous frappent après | 15 s | 6 s |
| instructions pour trouver le chemin | 429 000 | 137 000 |

`PathfindingService` de Roblox n'a pas été retenu : le simulateur y répond par une ligne droite, donc aucune partie ne prouverait rien ; chaque calcul attend une réponse et vaut pour un seul ennemi, quand une recherche en sert ici vingt.

| Seize labyrinthes serrés, 192 ennemis, 24 secondes | Avant | Après |
| --- | --- | --- |
| arrivés | 166 | 192 |

Chaque ennemi part d'un endroit d'où un passage à sa taille existe, lu sur les murs et non demandé au kit (`Dedale.blood`).

Ce que cela coûte au serveur, en instructions. Une image dure un trentième de seconde ; la boucle se répartit maintenant sur trois images au lieu d'une.

| | Avant | Après |
| --- | --- | --- |
| image la plus lourde, combat ouvert (`Foule`) | 9 100 | 4 400 |
| la même, vingt derrière un mur (`Twenty`) | 11 800 | 5 400 |
| la même, deux portes (`Cotes`) | 10 600 | 5 800 |
| un tour de dixième de seconde, combat ouvert | 4 100 | 4 200 |
| toute la partie `Twenty` | 711 000 | 827 000 |
| toute la partie `Cotes` | 479 000 | 782 000 |
| toute la partie `Dedale1` (quatre labyrinthes) | 1 995 000 | 1 539 000 |

Ne sont pas comptés : les rayons eux-mêmes, et la naissance des ennemis (vingt nés dans la même image coûtent environ 5 000).

## Ce qui n'est pas redessiné

- Derrière la caméra : rien. Dès qu'il revient dans l'image, le corps est où il doit être.
- Plus loin que `Far.Detail` de `HerosSettings` (50 studs) : sans les petits morceaux, et moins souvent : à 100 studs, dix fois par seconde au plus.
- Immobile : rien pour un corps de blocs, quinze fois par seconde pour un corps habillé, qui respire.

Un ennemi caché par un mur mais devant la caméra est dessiné : le savoir coûterait un rayon par corps.

## Limites

- Mesuré par le simulateur, jamais sur un vrai téléphone ni dans Roblox Studio. Ce que coûte à Roblox le déplacement des morceaux n'est pas compté.
- Un `WedgePart` : le simulateur le prend pour une boîte pleine. Les rampes sont prouvées avec des planches penchées seulement.
- Sur un rebord sans rampe, il cherche d'abord un détour : il saute après 9 secondes environ dans la partie `Etages`, contre une avant.
- Un passage de moins de deux studs peut ne pas être vu. Un gros ennemi passe par une porte plus étroite que lui, son milieu jamais dans un mur : c'était déjà le cas.
- Le second côté n'est cherché qu'à 8 et 16 studs de l'ennemi, en ligne droite : deux portes bien plus éloignées l'une de l'autre ne se partagent pas la troupe.
