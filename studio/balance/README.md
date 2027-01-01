# Équilibre d'un jeu

Joue trente jours d'un jeu fait par `studio game`, pour trois joueurs, dit ce qui ne va pas et propose des prix.

```sh
build/studio balance games/NOM              # ou une fiche seule
build/studio balance games/NOM --write      # écrit les prix dans la fiche, puis : build/studio game games/NOM
build/studio balance games/NOM --contenu    # quoi ajouter pour une soirée, une semaine, un mois
build/studio balance games/NOM --contenu semaine --write   # écrit ces lignes et leurs prix
build/studio balance games/NOM --compare    # la même visite, jouée dans le vrai jeu
build/studio balance games/NOM --json
```

- **Cinq genres** : simulateur, tycoon, obby, course, combat, et les variantes de `studio variant`, à pied ou en engin, avec ou sans arme.
- **Deux genres dans un jeu** : chaque moitié a ses lieux et ses règles, tout partage la bourse. Le joueur va là où l'argent vient le plus vite ; les machines tournent pendant ce temps. Le rapport dit combien de temps il passe dans chaque moitié.
- **`ameliorations` et `rebirth`** sont joués dans tous les genres. Un niveau est pris quand il coûte moins d'une minute de gains. Une renaissance vient quand tout est acheté une fois.
- **Rien n'est une moyenne.** Chaque marche, coup, retour d'objet, course, chute, vague, butin, œuf et achat est joué, avec la vraie carte et les réglages des kits. Trente jours : moins d'une seconde d'ordinaire, 3,5 au plus lent (deux genres avec combat).
- **Même fiche, même réponse.** Les œufs ont une graine fixe. Quatre autres tirages donnent la fin du contenu au plus tôt et au plus tard.
- **`--minutes N`** : avec `--compare`, N minutes au lieu de 10, 180 au plus, jamais plus qu'une visite.
- **`--write`** change seulement les nombres après `prix`, et seulement si tous les temps arrivent dans la cible. Sinon : rien n'est écrit, statut 2. Le refaire ne change plus rien. Une variante refuse : ses prix sont ceux du premier jeu.
- **`reglagesChanges`** : des réglages du jeu ne sont plus ceux de la fiche. Seule la fiche est simulée, sauf les rythmes, portées et durées des kits, lus dans le jeu.

## Constats

| Code | Sens |
| --- | --- |
| `impasse` | un achat jamais obtenu en trente jours |
| `attente` | plus d'une visite entière sans rien de nouveau |
| `fin` | tout est acheté avant la fin du mois |
| `vide` | rien ne s'achète |
| `monnaie` | une monnaie qui ne paie rien |
| `inutile` | un article battu par un autre, pas plus cher |
| `zone` | une zone qui ne rapporte pas plus que celles d'avant |
| `dominante` | presque tout l'argent vient d'un seul objet |
| `écart` | bien jouer fait finir au moins deux fois plus vite |
| `robux` | un produit en Robux achète tout, ou remplace plus d'une visite |

## Quoi ajouter

Un prix seul fait attendre. `--contenu` propose des lignes de fiche : zones avec leurs objets ou ennemis, articles, œufs, machines, circuits, et `avec ameliorations` pour de petits buts en chemin. Elles sont ajoutées une par une, chacune plus forte que la dernière, puis tout est joué et les prix sont trouvés comme les autres.

Trois durées, en temps de jeu du joueur régulier : une soirée (2 h), une semaine (7 visites d'une heure), un mois (30). Un jeu « tient » tant que chaque visite d'une heure apporte un achat nouveau ou une renaissance.

| Jeu | Aujourd'hui | Prix seuls | Avec des lignes |
| --- | --- | --- | --- |
| `RoyaumeMine`, une semaine | 3 min 42 | 2 h 58 | 8 h 03, 12 ajouts |
| `SkyJump`, une semaine | 1 min | 6 min | 7 h 52, 15 ajouts |
| `TycoonImpasse`, une semaine | 2 min | 3 min | 8 h, 17 ajouts |
| `SweetSpace`, un mois | 27 s | 6 min | 24 h environ, 31 ajouts : une fiche n'en tient pas plus |

- Soirée et semaine sont atteintes dans les seize fiches de `tests/game` et `tests/balance`. Le mois ne l'est dans aucune : une fiche tient 8 zones, 20 articles et 6 œufs. Le rapport donne alors la durée la plus longue trouvée, de 11 à 29 heures selon le genre.
- `--write` seul n'ajoute jamais de ligne. Avec `--contenu DURÉE`, il écrit lignes et prix ensemble ; sans durée, c'est la semaine. Le refaire ne change plus rien, et `--write` seul non plus.
- Les noms sont simples et se changent. Les nombres sont ceux qui ont été joués.
- De 1 à 24 secondes pour les trois durées : c'est pourquoi rien n'est cherché sans `--contenu`.
- Un débutant, dix minutes par jour, ne finit pas le contenu d'une semaine en trente jours : la visite d'une heure n'est pas la sienne.

## Sauts d'un obby

Un saut rate selon sa place : largeur du trou, hauteur, taille de la dalle, temps qu'elle reste. Les mains sont supposées (`targets.blood`), donc les étapes sont seulement classées, de la plus dure à la plus facile, avec la plus petite marge en studs. Le rapport joue aussi vingt tours entiers. Trois copies de `SkyJump`, dalles de 6,4, 4 et 2,4 studs : 9, 13 et 61 chutes par tour pour le régulier, et le même ordre pour les deux autres. Aucun kit n'a de piège qui se déplace : seuls la lave et les dalles qui clignotent sont jugées.

## Achats en Robux

Lus dans `ProduitsSettings` du jeu : ce que chaque produit achète, le temps de jeu qu'il remplace, et ce qu'un passe fait gagner. Leur prix en Robux n'est pas lu : rien ne dit s'il est juste.

## Les choix

Profils, mains des joueurs et temps voulus sont dans `targets.blood`, chacun avec sa raison. Ce sont des points de départ, pas des vérités. Les prix sont réglés pour le joueur régulier, avec le premier tirage d'œufs ; le rapport dit ce qu'ils donnent aux deux autres, et avec combien de tirages ils restent justes.

## La preuve

`--compare` ouvre le jeu dans le simulateur. Un joueur y suit les mêmes envies, mais lit dans le jeu sa vitesse, les blocs cassés ou revenus et l'argent affiché. Le rapport donne l'écart à chaque achat.

| Jeux comparés, trois joueurs, dix minutes | Argent | Temps |
| --- | --- | --- |
| les sept fiches de `tests/game`, avant et après `--write` | égal | 0,5 % au plus |
| les cinq de `tests/balance`, après `--write` | égal | 0,4 % au plus |
| fiches tirées au hasard : 61 simulateurs riches, 6 de chaque autre genre | égal | 0,1 % au plus |
| `ameliorations` : mine, filon, obby, combat | égal | 0,4 % au plus |
| `rebirth` : mine et tycoon, jusqu'à sept fois en dix minutes | égal | 0,4 % au plus |
| deux genres : tycoon et combat, course et tycoon, obby et mine, tycoon et mine | égal | 0,0 % |
| huit fiches après `--contenu --write` | égal | 0,5 % au plus |
| six variantes : bateau, vaisseau, canon, laser ; simulateur et combat | égal | 0,0 % |

`tests/balance` a un jeu par genre avec un défaut mis exprès. Le défaut est vu, puis les prix proposés l'enlèvent. Dans `CourseFin`, le contenu dure plus de dix fois plus longtemps, mais finit toujours avant le mois : des prix seuls n'y suffisent pas.

Une comparaison dure de 0,4 à 11 secondes : le simulateur joue 60 images par seconde, et c'est lui qui prend le temps.

Ce que cela ne prouve pas :

- Seule la première visite est comparée, dix minutes sans `--minutes`. Les jours suivants suivent les mêmes règles, mais ne sont pas rejoués.
- Les animaux sortis, les objets rares et le butin du vrai jeu sont donnés au calcul : les chances elles-mêmes ne sont pas comparées. Deux butins de même couleur se distinguent par l'argent gagné.
- Au-delà de 60 œufs, la comparaison s'arrête : la mémoire du simulateur n'y suffit pas.
- Le joueur marche, ou pilote, tout droit, et joue seul. Un engin tourne sur place, puis accélère ; la comparaison le pose à ces endroits, elle ne tient pas le volant.
- Roblox rend 1 % de vie par seconde. Le calcul le compte, le simulateur non : la comparaison joue sans.
- Objets et ennemis dans les mêmes zones : le calcul joue les deux, mais les ennemis n'y frappent pas qui récolte. La comparaison ne joue alors que la première moitié. Le rapport dit les deux.
- La moitié où le joueur n'est pas s'arrête, sauf les machines ; les ennemis le suivent quand il rentre à pied.
- La vitesse des mains, les chutes et le goût des joueurs sont supposés. Seuls de vrais joueurs les diront.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `targets.blood` | tous les choix, avec leur raison |
| `field.blood` | la fiche, la carte et les règles en nombres |
| `life.blood` | un joueur, coup par coup : envies, achats, menus |
| `vein.blood` | simulateur riche : filon rare, outils chargés ou larges, butin, animaux qui récoltent |
| `tycoon.blood` `parkour.blood` `race.blood` | tycoon, obby, course |
| `fight.blood` `arena.blood` | ennemis, vagues, butin ; les murs et le sol de la carte |
| `gun.blood` | les variantes : arme et engin |
| `quests.blood` `levels.blood` | quêtes, collection, heures à gain doublé ; améliorations |
| `halves.blood` | deux genres : où aller, et ce qui continue sans le joueur |
| `leap.blood` | la marge d'un saut, l'ordre des étapes, les tours entiers |
| `rebirth.blood` `robux.blood` | renaissances ; produits et passes |
| `content.blood` `names.blood` | les lignes à ajouter, et leurs noms |
| `build.blood` | de la fiche et des kits aux nombres |
| `price.blood` | les prix trouvés en jouant, et leur écriture |
| `findings.blood` | ce qui ne va pas |
| `play.blood` | la même visite dans le vrai jeu |
| `report.blood`, `main.blood` | le rapport et la commande |
