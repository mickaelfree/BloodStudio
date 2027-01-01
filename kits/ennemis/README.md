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
| les vingt ennemis, à chaque tour (dix par seconde) | 4 100 | 4 100 |
| un coup d'une attaque, au plus | 3 700 | 5 000 |

Le coup coûte plus cher parce qu'il regarde maintenant s'il y a un mur.

Refaire la mesure : un jeu avec les kits de `kits/tests/ennemis/kits` et les fichiers de `kits/tests/ennemis`, puis `studio play JEU --count` ; parties `Foule`, `FouleDos`, `FouleLoin`. Les quatre écrans sont comptés ensemble : diviser par quatre. Un joueur ne lance qu'une attaque à la fois : quatre des douze sont lancées pour de vrai, les huit autres seulement montrées aux écrans.

## Ce qui n'est pas redessiné

- Derrière la caméra : rien. Dès qu'il revient dans l'image, le corps est où il doit être.
- Plus loin que `Far.Detail` de `HerosSettings` (50 studs) : sans les petits morceaux, et moins souvent : à 100 studs, dix fois par seconde au plus.
- Immobile : rien pour un corps de blocs, quinze fois par seconde pour un corps habillé, qui respire.

Un ennemi caché par un mur mais devant la caméra est dessiné : le savoir coûterait un rayon par corps.

## Limites

- Mesuré par le simulateur, jamais sur un vrai téléphone ni dans Roblox Studio. Ce que coûte à Roblox le déplacement des morceaux n'est pas compté.
- Dans un labyrinthe serré de murs tirés au sort, 22 ennemis sur 192 n'étaient pas arrivés en 24 secondes, avant comme après : ils longent les murs, ils ne cherchent pas le chemin.
