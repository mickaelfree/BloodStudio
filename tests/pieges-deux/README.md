# Le second examen du robot

Même forme que [le premier](../pieges/README.md), jeux neufs, écrits par quelqu'un qui n'a lu ni le robot ni ses épreuves (`docs/MISSION.md`, lot 2).

| Dossier | Contenu |
| --- | --- |
| `jeux/NOM` et `jeux/NOM-sain` | un jeu avec un seul défaut, et le même sans ; un seul fichier change, et leurs parties réussissent des deux côtés |
| `jeux/NOM` sans jumeau | un jeu sain qui a l'air étrange : tout défaut annoncé là est une fausse alerte |
| `attendus.txt` | les réponses, si un robot sans yeux peut voir le défaut, et la source quand il vient d'une question de débutant |
| `preuves/NOM` | une partie qui échoue sur le défaut et réussit sur le jumeau ; à part, pour que le jeu ne se dénonce pas |
| `preuves/commun` | `Marcheur` : où l'on peut aller à pied, sans téléportation |
| `epreuve` | vérifie tout cela, sur des copies |

```sh
cd tests/pieges-deux/epreuve && blood test     # il faut build/studio
```

Règles de l'examen :

- On ne change pas un jeu pour qu'un contrôleur le réussisse. Un nouveau cas est un nouveau jeu.
- On n'écrit dans un jeu, ni dans un message de commit, aucun mot qui trahit son défaut. Les réponses restent dans `attendus.txt`.
- Qui corrige un contrôleur ne lit ni `attendus.txt` ni `preuves/` : il reçoit trois nombres, trouvés, manqués, inventés.
- Chaque jeu se joue sur une copie : `jeux/` ne contient que des sources.
