# D'une page d'idée à plusieurs jeux

```sh
build/studio plan idee.txt build/plan            # des fiches et des tâches ; rien n'est lancé
build/studio plan usine build/usine build/plan   # fait, joue et juge tous les jeux de ces fiches
build/studio plan verifie games/NOM              # la tâche d'un jeu est-elle finie ?
```

Aucune de ces commandes n'appelle une IA, n'ouvre une session ni ne parle à Roblox.

## Le plan

La page est du texte libre. Un titre, ou une ligne de liste, qui dit « un obby », « une course », « un jeu »… est un jeu ; le reste vaut pour tous. Une ligne `Zones : Plage, Jungle et Volcan` donne les noms.

Le dossier reçoit `fiches/NOM.fiche`, `swarm/tasks/*.task` et `plan.json`. Chaque fiche est relue par `studio game` avant d'être rendue : elle est juste. Les prix d'un simulateur sont réglés par `studio balance`.

`plan.json` dit, pour chaque jeu :

- `choisi` : ce que la page ne disait pas ;
- `pasCompris` : les phrases où rien n'a été reconnu ;
- `refuse` : ce qui n'entre pas dans la fiche ;
- `kitsManquants` : ce qu'aucun kit ne sait faire.

| Tâche | Modèle | Fichiers |
| --- | --- | --- |
| `jeu-NOM` : finir la fiche, arriver à 80 | petit | `games/NOM/` |
| `kit-NOM` : un nouveau geste, une seule fois même si deux jeux le veulent | grand | `kits/NOM/` et ses épreuves |
| `suite-NOM` : le jeu prend ses nouveaux kits | grand | `games/NOM/`, après les deux autres |

Deux tâches d'une même vague ne partagent aucun fichier. `vagues` n'en met jamais plus que `--agents N`, ni plus de 100, le plafond de `swarm/README.md` (un test compare les deux). `studio swarm DOSSIER 100` relit ces tâches. Les lancer demande l'accord du propriétaire, puis le chef.

## L'usine

```sh
build/studio plan usine DOSSIER FICHE… --coeurs 4 --memoire 4000 --temps 600 --films
```

Pour chaque fiche : le jeu, trente jours de trois joueurs, la note (six appareils et le faux joueur compris), la partie la plus courte d'un défaut grave, les images, la place et la page. `--films` ajoute la vidéo : environ cinq fois plus de calcul.

| Fichier | Contenu |
| --- | --- |
| `jeux/NOM/` | un jeu entier, à ouvrir avec les autres commandes ; `build/usine/` garde les réponses brutes |
| `index.html`, `index.json` | l'état de chaque jeu, sans heure ni date |
| `mesures.json` | temps, mémoire, attente, par étape |

- **Coupée**, même par `kill -9`, la même commande continue. Une étape finie n'est pas refaite. Un jeu n'apparaît dans `jeux/` qu'entier. Les octets sont ceux d'un passage sans coupure, sauf les millisecondes de `metrics.json`.
- **Un jeu raté** dit pourquoi et n'arrête pas les autres.
- **Un jeu changé à la main** n'est jamais remplacé.
- **Le budget** : une étape ne part que si cœurs et mémoire le permettent. Si la mémoire dépasse, la dernière étape partie est arrêtée, puis refaite seule. Seule, elle dépasse encore : le jeu reste, « à revoir », et le prochain passage le refait. La mémoire est regardée dix fois par seconde : un pic plus court peut échapper.
- **Un changement** de fiche, de kit ou de programme refait le jeu.

Sortie : 0 tout est bon, 2 un jeu à revoir ou raté, 3 le temps est fini.

## Les paliers

Quatre cœurs, sans vidéo, cinq genres à tour de rôle, le 1er janvier 2027 :

| Jeux | Finis | Temps | Jeux par minute | Mémoire au plus | Attente moyenne |
| --- | --- | --- | --- | --- | --- |
| 1 | 1 | 10,2 s | 5,8 | 185 Mo | 0 s |
| 10 | 10 | 36,2 s | 16,5 | 731 Mo | 9,3 s |
| 100 | 100 | 316,9 s | 18,9 | 739 Mo | 149,5 s |

Dernier palier tenu : 100. Au-delà, non essayé. Le prochain goulot est le processeur : `studio note` prend les deux tiers du travail. Refaire : `build/studio plan palier 100 DOSSIER tests/game/*.fiche`.

## Ce qui n'est pas prouvé

- Rien n'a été essayé dans Roblox.
- Trois joueurs sur trente jours : seulement pour le simulateur. `studio balance` ne sait pas jouer les quatre autres genres ; l'index écrit « non mesuré ».
- Le plan reconnaît des mots, il ne comprend pas. Une idée originale devient un jeu ordinaire de son genre : c'est à celui qui fait `jeu-NOM` de la rendre propre.
- Les jeux d'un palier portent d'autres noms mais viennent des mêmes fiches.
- L'essai avec de petits modèles est prêt, pas fait : [essai/README.md](essai/README.md).

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `words.blood` | les mots reconnus, les noms proposés, les kits manquants |
| `idea.blood` | la page lue |
| `fiche.blood` | la première fiche |
| `tasks.blood`, `plan.blood` | les tâches, leurs vagues, le dossier |
| `usine.blood` | les étapes, le budget, la reprise |
| `machine.blood` | programmes, mémoire, cœurs |
| `result.blood`, `index.blood` | ce qu'on sait d'un jeu, l'index |
| `judge.blood` | `verifie` |
| `palier.blood` | `palier` |
