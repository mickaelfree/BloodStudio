# Équilibre d'un jeu

Joue trente jours d'un jeu fait par `studio game`, pour trois joueurs, dit ce qui ne va pas et propose des prix.

```sh
build/studio balance games/NOM              # ou une fiche seule
build/studio balance games/NOM --write      # écrit les prix dans la fiche, puis : build/studio game games/NOM
build/studio balance games/NOM --compare    # la même visite, jouée dans le vrai jeu
build/studio balance games/NOM --json
```

- **Rien n'est une moyenne.** Chaque marche, coup, retour d'objet, œuf et achat est joué, avec la vraie carte et les réglages des kits. Moins d'une seconde pour trente jours.
- **Même fiche, même réponse.** Les œufs ont une graine fixe. Quatre autres tirages donnent la fin du contenu au plus tôt et au plus tard.
- **`--write`** change seulement les nombres après `prix`, et seulement si tous les temps arrivent dans la cible. Sinon : rien n'est écrit, statut 2. Le refaire ne change plus rien.
- **`reglagesChanges`** : des réglages du jeu ne sont plus ceux de la fiche. Seule la fiche est simulée, sauf `PerSecond`, `Reach`, `MostOut`, `MostOwned` et `Most`, lus dans le jeu.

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

`--compare` ouvre le jeu dans le simulateur. Un joueur y suit les mêmes envies, mais lit dans le jeu sa vitesse, les blocs cassés ou revenus et l'argent affiché. Le rapport donne l'écart à chaque achat. Sur 40 fiches tirées au hasard, trois profils : mêmes sommes partout, 1,4 % d'écart de temps au plus.

Ce que cela ne prouve pas :

- Seules les dix premières minutes sont comparées. Les jours suivants suivent les mêmes règles, mais ne sont pas rejoués.
- Les animaux sortis dans le vrai jeu sont donnés au calcul : les chances elles-mêmes ne sont pas comparées.
- Le joueur marche tout droit, sans contourner les objets. Il joue seul.
- La vitesse des mains et le goût des joueurs sont supposés. Seuls de vrais joueurs les diront.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `targets.blood` | tous les choix, avec leur raison |
| `field.blood` | la fiche, la carte et les règles en nombres |
| `life.blood` | un joueur, coup par coup |
| `price.blood` | les prix trouvés en jouant, et leur écriture |
| `findings.blood` | ce qui ne va pas |
| `play.blood` | la même visite dans le vrai jeu |
| `report.blood`, `main.blood` | le rapport et la commande |
