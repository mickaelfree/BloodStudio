# Un ressort à la place d'un `Tween` : mesuré, pas retenu

Un `Tween` interrompu repart de zéro, un ressort garde sa vitesse. Sur un bouton appuyé trois fois en 0,3 s, cela ne se voit pas : il n'y a donc pas de kit `ressort`.

L'à-coup est le plus grand changement de pas d'une image à l'autre, en pixels, après la première interruption. Le ressort fait neuf dixièmes du chemin dans le même temps que le `Tween`, avec à peu près le même rebond. Seuil choisi avant de mesurer, à 60 images par seconde : plus de 2 pixels, et au moins deux fois l'à-coup du ressort.

| Mouvement | 30 images/s | 60 images/s | 144 images/s |
| --- | --- | --- | --- |
| Dessus d'un bouton, 5 px en 0,07 s | 6,26 → 6,33 | 2,89 → 2,47 | 1,20 → 0,64 |
| Bord d'un bouton de 280 px, 0,1 s | 9,45 → 9,03 | 4,74 → 3,81 | 1,95 → 0,90 |
| Barre de vie de 300 px, trois coups de 30 px | 4,28 → 2,50 | 2,37 → 1,15 | 1,04 → 0,33 |
| Bord d'une fenêtre de 600 px, trois appuis | 50,17 → 43,84 | 24,05 → 14,41 | 10,03 → 3,75 |
| La même, ouverte, fermée, rouverte en 0,3 s | 38,22 → 30,68 | 20,40 → 10,04 | 9,01 → 2,90 |

Durées et courbes des boutons : `styles-jeu/code/EcranMouvement.blood`. Les trois dernières lignes sont inventées, pour chercher où un ressort servirait. La barre et la fenêtre rouverte passent le seuil de justesse, mais aucun jeu n'a encore cette fenêtre : les kits la cachent d'un coup, et les styles la font repartir de 0,82.

À reprendre si un jeu fait glisser un grand panneau, ou une caméra, que le joueur peut arrêter en route.

## Rejouer

`build/studio new /tmp/Mesure`, copier `Mesure.blood` dans `/tmp/Mesure/code/client/`, puis `build/studio play /tmp/Mesure` : les lignes sont dans `log`.

## Limites

C'est un calcul, avec les courbes du simulateur. Ni Roblox ni un œil humain ne l'ont confirmé.
