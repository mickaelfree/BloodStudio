# Chercher dans le dépôt

```
studio find épée                       au plus huit choix, le meilleur d'abord
studio find modele epee --add JEU      branche ce choix dans le jeu
studio find épée --images DIR          écrit DIR/index.html, avec une image par choix
studio find --list                     tout ce qui existe, avec la source de chaque objet
```

Français ou anglais, accents et petites fautes acceptés. Un mot de genre aide à choisir : `kit`, `écran`, `modèle`, `attaque`, `animation`, `effet`, `musique`, `son`. Un nom de style ou de jeu aussi : `boutique pirate`.

## Réponse

- `choices` : nom, genre, une phrase et `command`, la commande exacte.
- `source` et `license` : le fichier d'origine et la licence qu'il écrit lui-même (`SPDX`), sinon « à vérifier ».
- `read` : un mot corrigé, comme `botique → boutique`. `unknown` : un mot qui ne correspond à rien.
- Rien trouvé : `ok` est faux, `near` donne les mots proches, statut 2.
- `missing` : une partie du dépôt n'a pas pu être lue.

## Brancher

`--add` n'agit que si la demande est claire : le nom entier, sans mot inconnu ni corrigé. Sinon il montre les choix et ne change rien. Il refuse aussi un jeu qui ne se construit pas.

| Genre | Ce qui est fait |
| --- | --- |
| kit, attaque, animation, effet | `studio add` du kit qui le contient |
| écran | `studio ui`, dans le style déjà pris par le jeu si aucun n'est donné |
| modèle | le fichier va dans `models/`, avec une grille plus fine si une pièce est trop mince |
| son | kit `sons`, prise 1 dans `sons.txt`, fichiers dans `build/sons` |
| musique, petit son | une recette dans `sounds/` |

Recommencer ne change rien. `then` dit ce qui reste à faire. Un modèle n'est pas posé dans la carte, et un son reste muet dans Roblox tant que son fichier n'y est pas envoyé.

## D'où vient la liste

Elle est relue à chaque appel : `kits/`, `styles-jeu/`, les modèles de `examples/`, `games/` et `swarm/essais/`, `bloodstudio-audio list`, et les formes de `studio game`. Aucun nom d'objet n'est écrit dans ce code. `words.blood` ne connaît que la langue : y ajouter un synonyme s'il manque.

Essai : `bash tests/studio_find.sh [DOSSIER]`, environ 25 secondes. `DOSSIER` reçoit les pages d'images.
