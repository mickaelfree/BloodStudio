# Le premier mot

```sh
cd tools/mesure && blood run --release -- mot                     # tout, une petite heure
cd tools/mesure && blood run --release -- mot gros --avec AUTRE/build
```

Vingt-deux commandes qu'un agent lance souvent, cinq essais chacune, celui du milieu. Chaque essai a un jeu tout juste copié, sans `build/`. `petit` est `tests/game/RoyaumeMine.fiche`, `gros` est RucheDesVents ; les plus longues ne sont essayées que sur le petit. « Écart » : la différence entre le temps annoncé et le vrai. Machine : 4 cœurs Intel Xeon à 2,10 GHz, 15 Go, sans carte graphique. « Avant » : 7210eec2.

| Commande | premier mot, avant | après | plus long silence, avant | après | en tout, avant | après | écart du temps annoncé |
| --- | --- | --- | --- | --- | --- | --- | --- |
| petit/play | 335 ms | 335 ms | 335 ms | 335 ms | 337 ms | 337 ms | – |
| petit/game | 392 ms | 398 ms | 392 ms | 398 ms | 399 ms | 404 ms | – |
| petit/check | 70 ms | 71 ms | 70 ms | 71 ms | 71 ms | 72 ms | – |
| petit/add | 18 ms | 18 ms | 18 ms | 18 ms | 22 ms | 22 ms | – |
| petit/ux | 626 ms | 655 ms | 626 ms | 655 ms | 626 ms | 655 ms | – |
| petit/note | 11 ms | 12 ms | 8,9 s | 8,8 s | 12,8 s | 12,5 s | 324 ms |
| petit/robot | 11,8 s | 702 ms | 11,8 s | 4,0 s | 11,8 s | 11,9 s | 283 ms |
| petit/theme | 1,0 s | 703 ms | 1,0 s | 703 ms | 1,0 s | 1,1 s | 664 ms |
| petit/plan | 4 ms | 5 ms | 4 ms | 5 ms | 5 ms | 5 ms | – |
| petit/build | 29 ms | 31 ms | 29 ms | 31 ms | 30 ms | 32 ms | – |
| petit/make | 54,0 s | 702 ms | 54,0 s | 10,0 s | 54,0 s | 54,0 s | 1,2 s |
| petit/find | 99 ms | 94 ms | 99 ms | 94 ms | 100 ms | 94 ms | – |
| petit/change | 26 ms | 28 ms | 26 ms | 28 ms | 26 ms | 29 ms | – |
| petit/replay | 718 ms | 703 ms | 718 ms | 703 ms | 719 ms | 723 ms | – |
| petit/api | 58 ms | 57 ms | 58 ms | 57 ms | 58 ms | 58 ms | – |
| petit/balance | 73 ms | 72 ms | 73 ms | 72 ms | 73 ms | 72 ms | – |
| petit/world | 8 ms | 8 ms | 8 ms | 8 ms | 12 ms | 11 ms | – |
| petit/state | 83 ms | 88 ms | 83 ms | 88 ms | 83 ms | 88 ms | – |
| petit/lang | 243 ms | 246 ms | 243 ms | 246 ms | 249 ms | 251 ms | – |
| petit/context | 10 ms | 11 ms | 10 ms | 11 ms | 10 ms | 11 ms | – |
| petit/pret | 14,0 s | 703 ms | 14,0 s | 4,0 s | 14,0 s | 14,0 s | 389 ms |
| petit/film | 50,1 s | 702 ms | 50,1 s | 10,0 s | 50,1 s | 51,1 s | 5,2 s |
| gros/play | 8,5 s | 702 ms | 8,5 s | 4,0 s | 8,5 s | 8,3 s | 680 ms |
| gros/game | 9,6 s | 709 ms | 9,6 s | 4,0 s | 9,6 s | 10,2 s | 659 ms |
| gros/check | 145 ms | 137 ms | 145 ms | 137 ms | 147 ms | 140 ms | – |
| gros/add | 30 ms | 32 ms | 30 ms | 32 ms | 36 ms | 39 ms | – |
| gros/ux | 8,7 s | 702 ms | 8,7 s | 4,0 s | 8,7 s | 8,8 s | 1,2 s |
| gros/theme | 21,9 s | 703 ms | 21,9 s | 3,3 s | 21,9 s | 23,9 s | 987 ms |
| gros/plan | 5 ms | 5 ms | 5 ms | 5 ms | 5 ms | 5 ms | – |
| gros/build | 90 ms | 89 ms | 90 ms | 89 ms | 92 ms | 92 ms | – |
| gros/find | 97 ms | 100 ms | 97 ms | 100 ms | 97 ms | 101 ms | – |
| gros/change | 69 ms | 68 ms | 69 ms | 68 ms | 69 ms | 68 ms | – |
| gros/replay | 2,6 s | 702 ms | 2,6 s | 2,0 s | 2,6 s | 2,7 s | 100 ms |
| gros/api | 95 ms | 97 ms | 95 ms | 97 ms | 96 ms | 97 ms | – |
| gros/balance | 8,7 s | 702 ms | 8,7 s | 4,0 s | 8,7 s | 8,8 s | 1,0 s |
| gros/world | 14 ms | 14 ms | 14 ms | 14 ms | 20 ms | 25 ms | – |
| gros/state | 179 ms | 181 ms | 179 ms | 181 ms | 179 ms | 182 ms | – |
| gros/lang | 798 ms | 703 ms | 798 ms | 703 ms | 806 ms | 795 ms | – |
| gros/context | 18 ms | 20 ms | 18 ms | 20 ms | 18 ms | 21 ms | – |
