# Kit `menu`

Un seul bouton Menu qui ouvre une grille de tous les écrans du jeu : la place reste libre sur un téléphone. Un écran y entre tout seul ; celui des zones garde son bouton, qui montre l'objectif. Les réglages sont dans `MenuSettings`.

## Avec les écrans du jeu

`Screen: false` dans `MenuSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

Chaque écran garde alors son bouton `Open`, comme sans ce kit. Pour ouvrir un écran d'un kit : écrire le nom de son `ScreenGui` dans l'attribut `OpenPanel` du joueur, et `""` pour le fermer. L'attribut `MenuBadge` d'un écran dit combien de choses y attendent.
