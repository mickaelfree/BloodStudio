# L'examen du robot

Des petits jeux écrits par quelqu'un qui n'a lu ni le robot ni ses épreuves (`docs/MISSION.md`, lot 2). Ils servent à compter les défauts trouvés, les défauts manqués et les fausses alertes.

| Dossier | Contenu |
| --- | --- |
| `jeux/NOM` | un jeu avec un seul défaut ; ses parties réussissent quand même |
| `jeux/NOM-sain` | le même jeu, un seul fichier de différence, sans le défaut |
| `jeux/` : `silence vitrine ephemere descente abime` | des jeux sains qui ont l'air cassés |
| `attendus.txt` | les réponses : le défaut, l'endroit, ce que voit un joueur |
| `preuves/NOM` | une partie qui échoue sur le défaut et réussit sur le jumeau ; à part, pour que le jeu ne se dénonce pas |
| `preuves/commun` | `Marcheur` : où l'on peut aller à pied, sans téléportation |
| `epreuve` | vérifie toutes les preuves, sur des copies |

```sh
cd tests/pieges/epreuve && blood test     # il faut build/studio
```

Règles de l'examen :

- On ne change pas un jeu pour qu'un contrôleur le réussisse. Un nouveau cas est un nouveau jeu.
- On n'écrit dans un jeu aucun mot qui trahit son défaut. Les réponses restent dans `attendus.txt`.
- Chaque jeu se joue sur une copie : `jeux/` ne contient que des sources.

Limites. Les preuves de `belvedere`, `carillon`, `potager`, `crevasse` et `galerie` mesurent la scène avec un petit script ajouté à la copie, car une partie ne voit ni n'entend. `Marcheur` ignore les vraies formes et la vraie physique. Rien n'a été essayé dans Roblox.
