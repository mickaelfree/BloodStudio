# Garder une longue réponse

`studio robot`, `ux`, `poids`, `balance`, `note` et `play --count` répondent toujours la même chose au même jeu. Leur réponse est gardée dans `build/garde/` du jeu, et redonnée tant que rien de ce qui la fait n'a changé. Retirer ce dossier ne change que le temps.

Ce qui compte, par son empreinte :

| Réponse | Ce qui la fait |
| --- | --- |
| `robot` | le jeu en un seul programme, toutes les parties et promesses de `play/`, les mots demandés, le robot, la machine Luau |
| `ux` | ce programme, tous les scripts, la liste des kits, les appareils et les états demandés, `ux`, la machine Luau |
| `play --count` | le programme de chaque partie, `bloodstudio-vm` |
| `poids` | le programme de chaque partie et de son compteur, `bloodstudio-vm` |
| `balance` | tous les fichiers du jeu, les scripts des kits, les mots demandés, `balance`, `studio`, la machine Luau |
| la visite de `note` | ce programme, le nom du visiteur, `note`, la machine Luau |

Un octet de différence, et tout est refait. Les quatre dernières réponses restent : revenir en arrière retrouve la sienne. Un fichier abîmé n'est jamais cru.

Une réponse de `balance` plus courte qu'une seconde n'est pas gardée : la vérifier prendrait autant.

Ce que la montre ou un ordinateur occupé a coupé n'est jamais gardé : une partie arrêtée, une visite sans fin, des parties de `balance` trop lentes. `robot --preuves`, `ux --fix`, `ux --images` et `balance --write`, `--compare` ou `--contenu` se refont chaque fois.

Garder ne recrée jamais un jeu déplacé ou retiré : un outil qui finit juste après perd sa réponse.

`STUDIO_GARDE=0` refait tout et ne garde rien. `STUDIO_GARDE_DOSSIER` dit où garder : `note` travaille sur une copie et donne ainsi à ses outils le dossier du vrai jeu.

L'épreuve, `studio/judge/kept_tests.blood`, change dix fichiers un par un et compare chaque réponse avec celle de `STUDIO_GARDE=0`.

`studio play` garde ses parties autrement, fonction par fonction : `studio/project/kept.blood`.
