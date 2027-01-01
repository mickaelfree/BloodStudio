# Équilibre d'un jeu

Joue trente jours d'un jeu fait par `studio game`, pour trois joueurs, dit ce qui ne va pas et propose des prix.

```sh
build/studio balance games/NOM              # ou une fiche seule
build/studio balance games/NOM --write      # écrit les prix dans la fiche, puis : build/studio game games/NOM
build/studio balance games/NOM --compare    # la même visite, jouée dans le vrai jeu
build/studio balance games/NOM --json
```

- **Cinq genres** : simulateur, tycoon, obby, course, combat, et les variantes de `studio variant`, à pied ou en engin, avec ou sans arme.
- **Rien n'est une moyenne.** Chaque marche, coup, retour d'objet, course, chute, vague, butin, œuf et achat est joué, avec la vraie carte et les réglages des kits. Trente jours : moins d'une seconde, 1,2 au plus lent.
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

## Les choix

Profils, mains des joueurs et temps voulus sont dans `targets.blood`, chacun avec sa raison. Ce sont des points de départ, pas des vérités. Les prix sont réglés pour le joueur régulier, avec le premier tirage d'œufs ; le rapport dit ce qu'ils donnent aux deux autres, et avec combien de tirages ils restent justes.

## La preuve

`--compare` ouvre le jeu dans le simulateur. Un joueur y suit les mêmes envies, mais lit dans le jeu sa vitesse, les blocs cassés ou revenus et l'argent affiché. Le rapport donne l'écart à chaque achat.

| Jeux comparés, trois joueurs, dix minutes | Argent | Temps |
| --- | --- | --- |
| les sept fiches de `tests/game`, avant et après `--write` | égal | 0,5 % au plus |
| les cinq de `tests/balance`, après `--write` | égal | 0,4 % au plus |
| fiches tirées au hasard : 61 simulateurs riches, 6 de chaque autre genre | égal | 0,1 % au plus |
| six variantes : bateau, vaisseau, canon, laser ; simulateur et combat | égal | 0,0 % |

`tests/balance` a un jeu par genre avec un défaut mis exprès. Le défaut est vu, puis les prix proposés l'enlèvent. Dans `CourseFin`, le contenu dure plus de dix fois plus longtemps, mais finit toujours avant le mois : des prix seuls n'y suffisent pas.

Une comparaison dure de 0,4 à 11 secondes : le simulateur joue 60 images par seconde, et c'est lui qui prend le temps.

Ce que cela ne prouve pas :

- Seule la première visite est comparée, dix minutes sans `--minutes`. Les jours suivants suivent les mêmes règles, mais ne sont pas rejoués.
- Les animaux sortis, les objets rares et le butin du vrai jeu sont donnés au calcul : les chances elles-mêmes ne sont pas comparées. Deux butins de même couleur se distinguent par l'argent gagné.
- Au-delà de 60 œufs, la comparaison s'arrête : la mémoire du simulateur n'y suffit pas.
- Le joueur marche, ou pilote, tout droit, et joue seul. Un engin tourne sur place, puis accélère ; la comparaison le pose à ces endroits, elle ne tient pas le volant.
- Roblox rend 1 % de vie par seconde. Le calcul le compte, le simulateur non : la comparaison joue sans.
- `rebirth` n'est joué dans aucun genre, `ameliorations` ni dans le simulateur ni dans l'obby. Le rapport le dit.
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
| `price.blood` | les prix trouvés en jouant, et leur écriture |
| `findings.blood` | ce qui ne va pas |
| `play.blood` | la même visite dans le vrai jeu |
| `report.blood`, `main.blood` | le rapport et la commande |
