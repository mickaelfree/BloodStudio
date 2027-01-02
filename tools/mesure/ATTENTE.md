# Ce qui fait attendre

```sh
cd tools/mesure && blood run --release -- attente --page                 # refait le tableau, un quart d'heure
cd tools/mesure && blood run --release -- attente petit/note check       # ces lignes seulement
cd tools/mesure && blood run --release -- attente gros --avec AUTRE/build  # à côté d'une autre construction, un tour chacune
```

« Première » : un jeu tout juste copié, sans `build/`. « Deuxième » : les mêmes mots, juste après. « Après un changement » : une ligne de plus dans un script que toutes les parties lancent, le pire cas. `petit` est fait par `tests/game/RoyaumeMine.fiche`, `moyen` est CoinRush, `gros` est RucheDesVents. Trois tours, celui du milieu ; un seul quand une réponse dépasse deux secondes. `fenetre` va jusqu'à l'image entière, sans écran ; `accueil` est la fenêtre ouverte sans jeu ; `compte` est `studio play JEU --count`.

<!-- tableau -->
| Commande | première, avant | après | deuxième, avant | après | un changement, avant | après |
| --- | --- | --- | --- | --- | --- | --- |
| petit/check | 109 ms | 74 ms | 108 ms | 69 ms | 105 ms | 69 ms |
| petit/build | 34 ms | 30 ms | 37 ms | 32 ms | 35 ms | 40 ms |
| petit/play | 596 ms | 506 ms | 62 ms | 58 ms | 577 ms | 517 ms |
| petit/state | 159 ms | 114 ms | 172 ms | 111 ms | 146 ms | 117 ms |
| petit/query | 26 ms | 12 ms | 21 ms | 17 ms | 29 ms | 14 ms |
| petit/change | 83 ms | 37 ms | 60 ms | 41 ms | – | – |
| petit/undo | 35 ms | 32 ms | – | – | – | – |
| petit/context | 13 ms | 14 ms | 11 ms | 14 ms | 14 ms | 11 ms |
| petit/find | 78 ms | 103 ms | 103 ms | 102 ms | – | – |
| petit/fenetre | 527 ms | 386 ms | 498 ms | 411 ms | 531 ms | 383 ms |
| petit/accueil | 421 ms | 199 ms | 332 ms | 157 ms | – | – |
| petit/compte | 2,1 s | 907 ms | 1,6 s | 98 ms | 1,7 s | 785 ms |
| petit/ux | 791 ms | 785 ms | 730 ms | 149 ms | 844 ms | 796 ms |
| petit/robot | 15,9 s | 16,2 s | 16,4 s | 214 ms | 15,1 s | 16,3 s |
| petit/note | 14,1 s | 14,2 s | 14,2 s | 781 ms | 14,5 s | 14,3 s |
| petit/game | 642 ms | 541 ms | 124 ms | 124 ms | – | – |
| petit/theme | 1,4 s | 1,2 s | 1,3 s | 1,2 s | – | – |
| moyen/check | 63 ms | 59 ms | 36 ms | 33 ms | 35 ms | 34 ms |
| moyen/build | 55 ms | 53 ms | 27 ms | 27 ms | 28 ms | 28 ms |
| moyen/play | 53 ms | 52 ms | 28 ms | 29 ms | 44 ms | 43 ms |
| moyen/state | 71 ms | 65 ms | 39 ms | 39 ms | 40 ms | 39 ms |
| moyen/query | 5 ms | 4 ms | 5 ms | 4 ms | 5 ms | 4 ms |
| moyen/change | 11 ms | 11 ms | 9 ms | 9 ms | – | – |
| moyen/undo | 9 ms | 11 ms | – | – | – | – |
| moyen/context | 2 ms | 3 ms | 2 ms | 2 ms | 2 ms | 2 ms |
| moyen/find | 72 ms | 72 ms | 71 ms | 72 ms | – | – |
| moyen/fenetre | 269 ms | 267 ms | 239 ms | 235 ms | 245 ms | 242 ms |
| moyen/accueil | 330 ms | 160 ms | 301 ms | 138 ms | – | – |
| moyen/compte | 68 ms | 54 ms | 58 ms | 29 ms | 60 ms | 46 ms |
| moyen/ux | 203 ms | 213 ms | 200 ms | 91 ms | 207 ms | 203 ms |
| moyen/robot | 447 ms | 459 ms | 449 ms | 94 ms | 480 ms | 432 ms |
| moyen/note | 736 ms | 656 ms | 757 ms | 297 ms | 698 ms | 686 ms |
| gros/check | 198 ms | 149 ms | 189 ms | 139 ms | 198 ms | 139 ms |
| gros/build | 99 ms | 91 ms | 93 ms | 107 ms | 100 ms | 102 ms |
| gros/play | 10,7 s | 8,4 s | 122 ms | 119 ms | 10,5 s | 8,3 s |
| gros/state | 245 ms | 168 ms | 256 ms | 166 ms | 245 ms | 166 ms |
| gros/query | 77 ms | 32 ms | 55 ms | 30 ms | 60 ms | 39 ms |
| gros/change | 180 ms | 107 ms | 214 ms | 139 ms | – | – |
| gros/undo | 114 ms | 60 ms | – | – | – | – |
| gros/context | 21 ms | 26 ms | 18 ms | 22 ms | 18 ms | 17 ms |
| gros/find | 73 ms | 88 ms | 92 ms | 97 ms | – | – |
| gros/fenetre | 933 ms | 576 ms | 946 ms | 569 ms | 932 ms | 571 ms |
| gros/accueil | 337 ms | 180 ms | 316 ms | 154 ms | – | – |
| gros/compte | 44,9 s | 13,0 s | 41,2 s | 284 ms | 39,7 s | 12,8 s |
| gros/ux | 10,7 s | 9,0 s | 9,1 s | 302 ms | 9,2 s | 9,6 s |
| gros/robot | 52,9 s | 49,1 s | 49,1 s | 249 ms | 47,8 s | 48,6 s |
| gros/note | 70,3 s | 65,3 s | 68,5 s | 1,9 s | 67,9 s | 66,5 s |
| gros/game | 12,0 s | 10,6 s | 12,5 s | 9,3 s | – | – |
| gros/theme | 26,5 s | 23,8 s | 26,5 s | 16,5 s | – | – |
<!-- fin du tableau -->

Mesuré le 1er janvier 2027 sur quatre cœurs, les deux constructions en alternance. « Avant » : la base de la tâche `reponse-immediate`, `claude/elegant-hopper-lkqaj4`. Les lignes `petit/check`, `petit/note`, `gros/check`, `play`, `state`, `fenetre`, `accueil` et `note` ont été refaites après la dernière fusion ; les autres sont d'une heure plus tôt. Le même travail bouge de 15 % d'un tour à l'autre : un écart plus petit ne dit rien.

## D'où venaient les plus longues attentes

| Attente | Cause | Maintenant |
| --- | --- | --- |
| `studio desk` sans jeu, dans une archive neuve : 18 s avant de chercher un écran | pour connaître les genres, la page d'accueil fabriquait et jouait un jeu entier de chacun ; et l'archive n'emportait pas leurs départs | elle ne demande que les fautes du texte, et l'archive a les départs : 0,17 s |
| `note`, `robot`, `ux` une deuxième fois : 68, 49 et 9 s | tout était rejoué, même sans rien changer | la réponse est gardée avec l'empreinte de ce qui la fait ([garde](../../studio/garde/README.md)) |
| `play --count` : 45 s | une partie après l'autre, sur un seul cœur | une partie par cœur : 13 s |
| `play` la première fois : 11 s | une longue partie commencée en dernier faisait attendre seule | les plus longues d'abord : 8,4 s |
| `desk` jusqu'à la scène : 0,95 s | les objets lus en quatre fois, le jeu entier relu à chaque fois ; la place construite après | une lecture, et la place pendant ce temps : 0,57 s ; la fenêtre, elle, s'ouvre en 0,2 s |
| `check` : 198 ms | chaque propriété d'un écran recoupait toute la liste des propriétés ; le lecteur du jeu entier faisait seul ce que chaque script dit de lui-même | la liste est cherchée sur place, et les scripts sont lus sur tous les cœurs : 139 à 149 ms |

## Ce qui attend encore

- **Après un changement, `robot` et `note` rejouent tout** : 16 s sur un petit jeu, une minute sur un gros. Le robot est le plus long. Le temps part dans les scripts du jeu ; compiler la machine Luau autrement (`-O3`, `-flto`) ne change rien, essayé.
- `theme` joue le jeu avant d'écrire un style. `--vite`, sur `task/boucle-eclair`, l'écrit sans le jouer.
- `studio game` sur RucheDesVents n'a pas de deuxième fois : chaque passage déplace encore des retouches, et le jeu change.
- Pendant les 0,6 s de lecture, la fenêtre est dessinée mais ne répond pas.
