# De vrais projets dans le studio

Un développeur arrive avec son jeu, pas avec une fiche. Ce banc prend 54 projets Roblox publics, à une révision fixe, et passe chacun par les vraies commandes du studio.

```sh
bash tools/build-tools.sh outils
build/bloodstudio-outils projets                       # reçoit ce qui manque, rejoue tout, dit les écarts
build/bloodstudio-outils projets --seul Iris           # un seul
build/bloodstudio-outils projets --sans-robot          # deux fois plus vite : le robot prend des minutes sur les plus grands
build/bloodstudio-outils projets --write               # écrit dans la liste ce qui a été vu
```

Code 0 : tout est comme la liste le dit. Code 1 : un écart, ou un projet qui n'a pas pu être reçu. Sans réseau, chaque projet absent est dit `IGNORÉ` et le banc n'est pas réussi.

- **Rien d'eux n'est dans ce dépôt** : `liste.txt` garde l'adresse, la révision, la licence écrite (MIT, Apache-2.0, MPL-2.0) et le résultat attendu. Les copies et les détails vont dans `build/projets`, ou dans `--dossier`.
- Ce sont des données. Leurs scripts ne jouent que dans le simulateur, sans réseau ni clé ; aucun de leurs programmes ne se lance.
- Git reçoit la révision exacte ; une copie changée est refusée.

## Les étapes

| Étape | Ce qui est fait |
| --- | --- |
| `import` | le projet Rojo, tel qu'il sort de Git, ou la place |
| `check`, `api` | `studio check`, `studio api check` |
| `build`, `relire` | construit deux fois, puis relu et reconstruit : les mêmes octets |
| `play` | deux joueurs arrivent, l'un part, 16 secondes, avec `bloodstudio-luau` s'il est là |
| `vm` | la même partie dans la machine en Blood, qu'un studio copié a seule |
| `robot`, `context` | le faux joueur ; la carte du code |
| `change`, `undo` | le premier bloc avance de 3, puis tout redevient comme avant |
| `add` | le kit `monnaie` |
| `desk` | la fenêtre, sans écran, en image |

| Mot | Sens |
| --- | --- |
| `refus_juste` | le projet a vraiment ce défaut, ou demande ce qu'aucun outil ne peut donner |
| `refus_faux` | le projet a raison, le studio a tort |
| `plantage` | un programme s'arrête sans réponse |
| `lent` | plus de dix secondes, ou arrêté après 150 |
| `mensonge` | la réponse dit oui, et ce n'est pas vrai |
| `absent` | l'étape n'a pas de sens ici (aucun bloc), ou celle d'avant a échoué |
| `refus` | à juger par une personne |

`studio robot` répond 0 dès qu'il a joué : les défauts qu'il accuse ne sont pas jugés ici.

## Avant les corrections (base `fe79f805`)

```
étape     marche refus_juste refus_faux refus plantage lent mensonge absent
import        34           0          0    20        0    0        0      0
check         31           0          0     3        0    0        0     20
api           24           0          0    10        0    0        0     20
build         34           0          0     0        0    0        0     20
relire        34           0          0     0        0    0        0     20
play          23           0          0    10        0    1        0     20
vm            32           0          0     0        2    0        0     20
robot         24           0          0     0        0   10        0     20
context       34           0          0     0        0    0        0     20
add           34           0          0     0        0    0        0     20
change         9           0          0     1        0    0        0     44
undo           9           0          0     0        0    0        1     44
desk          34           0          0     0        0    0        0     20
```
