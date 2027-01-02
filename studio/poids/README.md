# Ce qui ferait ramer un téléphone

```
studio poids JEU [PARTIE]          cinq lignes, la plus lourde d'abord, avec le remède
    --tout                         tous les nombres, et d'où vient chaque limite
    --avant DOSSIER                le gain d'une correction : DOSSIER est le jeu d'avant
    --budget FICHIER               sortie 1 si une limite écrite est passée
    --minutes N                    laisse chaque partie continuer N minutes (30 au plus)
    --json                         la même réponse pour un programme
```

Sortie : 0 rien de trop lourd, 2 quelque chose l'est ou le jeu ne se lance pas, 1 un budget est dépassé. Rien n'est écrit dans le jeu. **Rien n'est mesuré sur un vrai téléphone** : aucun nombre d'images par seconde n'est donné.

Un budget est un mot et un nombre par ligne, `#` pour un commentaire : `ecran.cree 60`, `octets.descend 5000`, `place 3000000`. Un mot inconnu est refusé, avec la liste. Une partie non comptée fait échouer le budget.

## Des milliers de blocs libres

```
studio poids blocs JEU|PLACE.rbxl [PARTIE]   lesquels ancrer, lesquels réunir, et le gain, joué
    --vers SORTIE.rbxl                       écrit la place allégée ; celle d'origine ne change pas
    --sans-jouer                             les nombres seulement ; --json pour un programme
```

Une ville reçue de 20 800 briques libres devient 964 blocs, et la même image. Avant, le simulateur n'a pas assez de mémoire pour la jouer ; après, la partie passe. `studio poids JEU`, `studio terrain lire PLACE` et `studio world recevoir JEU` disent les mêmes nombres quand il y en a beaucoup.

- **À ancrer** : un bloc libre, droit, posé sur ce qui ne bouge pas, son milieu au-dessus de son appui. Restent libres, avec la raison : ce qui ne repose sur rien, ce qui penche, ce qu'une soudure, une contrainte ou une force tient, un personnage ou un véhicule, et ce qu'un script nomme, lui ou son dossier.
- **À réunir** : des blocs du même dossier, du même nom, avec les mêmes propriétés, qui ont une face entière en commun. Jamais un bloc qui contient quelque chose.
- **Le gain** est celui du simulateur, pas d'un téléphone. Une partie qui passait et ne passe plus empêche d'écrire la place.
- Pas vu : un script qui parcourt toute la carte sans nommer personne ; un bloc posé sur le sol lisse, qui reste libre ; le dessin d'une matière, qui recommence une fois par bloc réuni.

## Comment c'est compté

Les parties de `play/` sont jouées une fois, chacune avec deux compteurs :

- la sonde (`probe.blood`) s'ajoute au programme de la partie, entre le simulateur et les scripts, sur une seule ligne. Elle prend la place de quelques fonctions du simulateur (créer, détruire, changer, envoyer) et note la ligne du script qui les appelle ;
- `bloodstudio-vm --count` compte les instructions.

`studio/sim` ne change pas et ne sait rien de la sonde : une partie que personne ne compte est, octet pour octet, celle d'avant.

Seuls le serveur et un joueur sont comptés. Une valeur est **tenue trois secondes de suite** : un écran qui s'ouvre ou une vague qui arrive est un à-coup, pas un poids. Ce qui grossit (objets, tables) est rejoué avec une minute de plus où personne ne fait rien : seul ce qui grossit encore est dit.

Deux mesures d'une même famille dans un même script font une seule cause ; l'autre est sous « et aussi » (`--tout`).

Quand plus de 400 blocs libres bougent à la fois, ou plus de 150 pendant longtemps, la chute est arrêtée pour que la partie finisse : la cause est dite en premier, « la partie s'arrête ici ». Sans cela, `studio play` répond « Luau: time limit exceeded ».

## Les limites

Roblox dit que ces choses coûtent, et donne rarement un nombre. Lu le 1er janvier 2027 dans `Roblox/creator-docs`, révision `5ed90bf4`. Tout est dans `limits.blood`, avec la page de chacune.

**Écrites par Roblox** :

| Mot | Limite | Page |
| --- | --- | --- |
| `message.monte` | 500 messages par seconde et par joueur | `reference/engine/classes/RemoteEvent` |
| `vue` | 1 000 dessins ; ici les sortes de forme et de matière, donc un minimum | `performance-optimization/design`, donné en exemple pour un appareil modeste |
| `triangles` | 1 000 000 | la même |
| `place` | 100 Mo | `projects/place-files` |

**Suppositions**, au-dessus de ce que font tous les jeux et les kits du dépôt. Compté le 1er janvier 2027 : les 6 jeux de `games/`, un jeu neuf pour chacune des 15 fiches de `tests/game`, et chaque dossier de `kits/tests` avec ses kits et ses propres parties. 87 jeux, 1 342 parties. Aucune alarme sur les jeux et les fiches ; quatre sur des épreuves qui exagèrent exprès, et elles disent vrai : deux tricheurs qui envoient 100 000 caractères à la fois (`echange`, `pets`), vingt animaux donnés un par un à quatre joueurs (`petsfoule`, redessinés en entier à chaque don), et un robot qui relit sans arrêt les zones du boss (`boss`). Sur une machine chargée, deux parties de `animateur` dépassent le temps et sont dites non comptées ; seules, elles passent.

| Mot | Limite | Compté, calculé ou estimé |
| --- | --- | --- |
| `instructions` | 200 000 par trentième de seconde, celle de `studio/vm` | compté |
| `ecran.cree`, `ecran.touche` | 300 et 3 000 par seconde | compté ; un élément changé dix fois dans une image compte une fois |
| `objet.cree` | 300 par seconde | compté |
| `corps` | 150 blocs libres éveillés | compté ; des blocs soudés en font un |
| `blocs.libres` | 1 000 blocs libres posés sans bouger | lu dans la place |
| `vivant`, `table` | 300 objets et 1 200 cases de plus par minute | compté ; `table` ne voit que `table.insert`, et laisse une table qui a raccourci une fois |
| `message.descend` | 50 par seconde vers un joueur | compté |
| `octets.descend`, `octets.monte` | 20 000 par seconde | estimé : la règle du simulateur, Roblox ne donne pas la sienne |
| `replique` | 3 000 changements par seconde | compté |
| `grains` | 2 500 à moins de 200 studs | estimé : `Rate` × vie moyenne. `Rate` est coupé à 100, ce que fait un téléphone (`effects/particle-emitters#rate`) |
| `lampes`, `ombres` | 60 et 15 à moins de 200 studs | compté |
| `objets.vus` | 5 000 blocs dans la vue la plus chargée | calculé : 25 endroits, 8 directions, 500 studs ; un mur ne cache rien |
| `objets.envoyes`, `fichiers`, `attentes` | 20 000, 300, 30 | compté |

Triangles : un bloc en a 12, un coin 8 ; une boule (224) et un cylindre (96) sont estimés ; une forme gardée dans la place ([maillage](../maillage/README.md)) est comptée à son niveau le plus fin ; une forme de Roblox ne l'est pas et c'est dit. Images : 4 octets par point, donc au plus.

## Preuves

Treize petits jeux, chacun lourd d'une façon, et leur jumeau corrigé (`heavy_tests.blood`) : la vraie cause est première treize fois, le jumeau n'a aucune cause, et `--avant` dit le gain.

## Ce qui n'est pas vu

- Les kilo-octets réels d'un message, le temps du réseau, la mémoire du moteur : Roblox ne les donne pas.
- Une table remplie par `t[k] = v` ou `t[#t + 1] = v`.
- `SetAttribute` : un attribut changé par le serveur part aussi chez les joueurs, et n'est pas dans `replique`.
- La machine donne la ligne du Luau. Celle du `.blood` est retrouvée par ses mots ; quand plusieurs lignes disent la même chose, les mots sont donnés à la place du numéro.
- Une partie qui ne passe pas par un endroit n'en dit rien.
