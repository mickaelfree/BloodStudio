# Kit `monnaie`

Une monnaie gardée d'une visite à l'autre : la gagner, la dépenser, l'afficher et la classer. Les réglages sont dans `MonnaieSettings` ; les fonctions du module, en tête de `code/server/Monnaie.blood`.

## Avec les écrans du jeu

`Screen: false` dans `MonnaieSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

La somme d'un joueur est dans ses attributs : `Money` pour la première monnaie, `Money_NOM` pour les autres. `Nombres.short(somme)` l'écrit courte, dans sa langue. `Annonces.say` reste là : les messages des kits et les tiens passent un à la fois.

## Une monnaie que l'on découvre

`Table { Name: "Gems", Hidden: true }` dans `Others` : ni ligne à l'écran ni colonne dans les scores tant que le joueur n'en a pas eu. Ensuite la ligne reste, même à zéro et aux visites suivantes. L'attribut `Had_Gems` du joueur le dit aux écrans du jeu.
