# ensemble : dix agents dans le même jeu

Dix vrais programmes changent en même temps un jeu d’essai fait d’une fiche : cartes, modèles posés, écrans, réglages, modèles, scripts et fiche. Cinq par la ligne de commande, cinq par MCP. Autour d’eux, une vraie fenêtre est ouverte, un programme joue et construit sans arrêt, un autre regarde si le jeu est entier, et un dernier lance des changements qu’il tue au milieu.

```sh
make game-tools
cd tests/ensemble && blood build --release ensemble.main --opt 2 -o /tmp/ensemble
/tmp/ensemble "$PWD/../../build" /tmp/essai --texte change                 # mille changements, 30 s
/tmp/ensemble "$PWD/../../build" /tmp/essai2 --texte change --pause 500 --changements 400
/tmp/ensemble "$PWD/../../build" /tmp/essai3 --copies --changements 200    # dix copies, réunies en même temps
```

Le dossier doit être nouveau ; le jeu d’essai s’y fabrique et se jette. La sortie est du JSON, et vaut 0 seulement si tout est passé sans perte, sans refus inutile et sans jeu cassé.

| Option | Effet |
| --- | --- |
| `--agents N`, `--changements N` | 10 et 1000 sans rien |
| `--pause MS` | un agent réfléchit entre deux changements ; sans elle, personne ne souffle |
| `--texte change` | les scripts et la fiche passent par `studio change … edit` ; `main` : un agent sans MCP récrit le fichier lui-même, comme avant |
| `--calme` | les dix seuls, sans fenêtre, sans parties, sans programmes tués |
| `--autour parties,regard,tueur,fenetre` | seulement ces voisins-là, pour voir ce que chacun coûte |
| `--doux` | les voisins tournent en basse priorité (`nice -n 19`) |
| `--sans-fenetre` | sans la fenêtre (elle demande `xvfb-run`) |
| `--copies` | chacun sur sa copie, puis dix `join --write` en même temps |

Un changement sur dix touche une chose que les dix changent aussi. Un refus est **utile** si un autre a vraiment changé cette chose depuis que l’agent l’a lue ; sinon il est inutile. Un changement est **perdu** si, à la fin, la dernière valeur acceptée n’est pas dans le jeu.

## Ce qui a été mesuré

Le 1er janvier 2027, machine cloud à 4 cœurs, jeu `RoyaumeMine` : 806 objets, 83 fichiers. « Avant » : `studio/ops` et `studio/mcp` du matin du 1er janvier 2027.

| | Avant | Après |
| --- | --- | --- |
| **mille changements, sans souffler** | 848 faits, 80 s | 1000 faits, 24 à 30 s |
| refus inutiles | 2001 | 0 |
| refus utiles | 0 | 18 à 26 |
| du premier essai au changement fait : moitié, 95 sur 100 | 89 ms, 1802 ms | 155 à 190 ms, 643 à 786 ms |
| **un changement par agent toutes les 0,5 s** | 400 faits, 47 s | 400 faits, 25 s |
| refus inutiles | 161 | 0 |
| du premier essai au changement fait : moitié, 95 sur 100 | 130 ms, 1363 ms | 37 à 39 ms, 132 à 134 ms |
| un appel : moitié, 95 sur 100 | 51 ms, 430 ms | 37 à 38 ms, 117 à 124 ms |
| le même, `--calme` : un appel | pas mesuré | 24 ms, 54 ms |
| **dix copies réunies en même temps** | n’existait pas | 10 sur 10, la première finie en 8 s, la dernière en 23 s |
| changements perdus | 0 | 0 |
| jeux cassés vus en route, et à la fin | 0 | 0 |
| programmes tués au milieu, sur les mille | 234 sur 244 | 87 sur 94 et 97 sur 103 |
| octets lus par agent, pour cent changements | 0,5 à 5,2 Mo | 0,7 à 1,6 Mo |

À lire ainsi :

- Le but de 50 ms à dix est tenu pour la moitié des changements quand chacun prend le temps de réfléchir, pas pour tous : les parties et la fenêtre occupent trois cœurs sur quatre. Sans elles, 54 ms pour 95 sur 100.
- Dix programmes qui écrivent sans jamais souffler font la queue : un seul écrit à la fois, 24 à 30 ms par changement.
- Les deux `play` et `build` en boucle n’ont refusé ni retardé personne après ; avant, chaque `build` demandé par MCP refusait tous les changements des autres sessions.
- Les octets sont surtout des scripts entiers relus avant de les changer.

Mesuré de nouveau après le journal commun et la basse priorité, le même jour : mille changements sans souffler, 1000 faits en 26 s, 0 refus inutile ; un changement par agent toutes les 0,5 s, trois essais, 0 refus inutile, un appel à 39 à 41 ms, 112 à 116 ms pour 95 sur 100 ; dix copies, 10 sur 10, de 10 à 30 s.

## Où passe le temps

Un changement par agent toutes les demi-secondes, 300 changements par ligne (`tout` et `--doux` : trois essais de 300 ou 400). Un appel, en millisecondes :

| Autour des dix | Moitié | 95 sur 100 |
| --- | --- | --- |
| rien (`--calme`) | 26 | 57 |
| la fenêtre seule | 26 | 63 |
| le contrôle du jeu seul | 26 | 64 |
| les programmes tués seuls | 29 | 79 |
| les parties et `build` en boucle seuls | 34 | 105 |
| tout | 44 à 52 | 155 à 198 |
| tout, en basse priorité (`--doux`) | 29 à 36 | 78 à 100 |

C’est surtout le processeur : avec les mêmes voisins en basse priorité, le temps à 95 sur 100 tombe de moitié, et il se joue autant de parties (69 et 74, contre 72 et 76). Le reste est la file de ceux qui écrivent. La machine était plus lente que pour le tableau du haut (132 ms) : comparer les lignes entre elles.

Depuis, `studio play`, `build`, `robot`, `note` et les autres longues commandes qui n’écrivent pas dans le jeu passent après les autres quand la machine est pleine (`studio/forge/calm.blood`), par la ligne de commande comme par MCP. Seul sur la machine, `play` met le même temps : 604 à 720 ms avec, 651 à 690 ms sans, trois fois huit parties de chaque.
