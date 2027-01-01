# git : garder et partager un jeu sans le programme `git`

`build/bloodstudio-git` lit et écrit un vrai dépôt Git, en Blood. Les versions faites ont les mêmes numéros que celles de `git`, et les deux programmes peuvent travailler dans le même dossier.

```sh
bash tools/build-tools.sh git
build/bloodstudio-git status JEU
build/bloodstudio-git commit JEU --message 'Un pont' maps src     # ces chemins seulement
build/bloodstudio-git update JEU                                  # recevoir et avancer
build/bloodstudio-git share JEU --message 'Un pont' maps src      # garder, placer après les autres, envoyer
```

`build/bloodstudio-git` seul donne la liste. Chaque réponse est une ligne de JSON. `--date '1700000000 +0100'` remplace l'horloge. Sortie 0, ou 2 si c'est refusé.

`update` et `share` rendent `state` et `message`, la phrase que montrent `studio sync` et `studio share` ; `why` et `path` disent ce qui gêne.

| `state` | Sens |
| --- | --- |
| `updated`, `same`, `ahead`, `sent` | fait, ou rien à faire |
| `alone` | la branche ne suit rien en ligne |
| `offline` | rien reçu ; `why` dit pourquoi, même si le serveur a répondu |
| `blocked`, `apart` | un fichier a changé des deux côtés, ou les versions ont divergé : rien n'a bougé |
| `unsent` | gardé ici, pas envoyé |
| `not_git`, `not_covered`, `busy`, `broken`, `bad_ask`, `disk`, `refused` | arrêté avant de commencer |

## En ligne

- L'adresse est celle de `git` : un dossier, `file://`, ou `https://`. `http://` seulement pour `127.0.0.1`. `ssh` est refusé.
- `STUDIO_HTTPS` choisit qui parle HTTPS, comme pour [`cloud`](../cloud/README.md) : `curl` s'il est absent, ou le chemin complet de `bloodstudio-https`.
- Le jeton est dans `STUDIO_GIT_TOKEN`. Il part seulement vers `github.com`, ou vers `STUDIO_GIT_HOST`. Il passe par un tuyau : jamais dans un argument, un fichier ou une réponse.
- Seule la branche suivie est reçue ou envoyée, en avant seulement. Aucun envoi forcé, aucun effacement. Une branche réécrite en ligne est refusée.
- Si la réponse à un envoi se perd, le programme redemande au serveur où en est la branche avant de répondre.

## Ne rien perdre

- Les objets sont sur le disque avant l'index, l'index avant la branche. Arrêté n'importe où, même par une coupure de courant, le programme laisse un dépôt sain ; la même commande finit le travail.
- Un fichier est remplacé par un échange en une fois, après avoir été comparé à la version. S'il a été sauvé entre-temps, il est remis à sa place, ou gardé dans `.git/bloodstudio-room/garde-…`, et `why` le dit.
- Un fichier inconnu de Git n'est jamais recouvert, même s'il est caché par `.gitignore` (`git` le recouvre).
- Le programme prend les verrous de `git` (`index.lock`, `BRANCHE.lock`). Un verrou qu'il a laissé en mourant est reconnu et repris ; celui d'un autre est respecté.

## Refusé, sans rien toucher

Sous-modules, LFS et autres filtres, dépôt partiel, index de version 3 ou 4, index partagé, `reftable`, SHA-256, `core.worktree`, disque qui confond les majuscules, signature des versions, `includeIf` sans nom dans l'environnement, fusion ou `rebase` en cours, fins de ligne Windows à écrire, noms qui ne sont pas en UTF-8, variables `GIT_DIR` et semblables.

## Différences avec `git`

- Deux versions qui changent le même fichier sont refusées, même à des lignes différentes. `git rebase` mélange les lignes.
- Un fichier renommé d'un côté et changé de l'autre est refusé. `git` devine le renommage.
- Un fichier local qui contient déjà ce qui arrive n'arrête pas `update`. `git` refuse.
- Une branche effacée en ligne n'est pas recréée : `offline`. `git push` la recrée.
- Les programmes de `.git/hooks` ne sont pas lancés. Vers un dossier qui a les siens, l'envoi est refusé.
- La date est écrite en temps universel (`+0000`), sauf `--date`.

## Limites

- Essayé sur Linux. Jamais contre un serveur en ligne.
- Un fichier de plus de 1 Gio est refusé. Un objet est lu en entier en mémoire, un paquet reçu aussi.
- Un éditeur qui garde un fichier ouvert et continue d'y écrire pendant l'échange écrit dans l'ancien ; un éditeur qui sauve par remplacement n'a pas ce défaut.
- Pas de `clone`, de changement de branche, ni de ménage (`gc`).

## Épreuves

`cd studio && blood test git`, après `make game-tools`. Le vrai `git` est témoin : s'il manque, chaque épreuve qui en a besoin le dit et n'est pas jouée. Celles de `power_tests.blood` et la dernière de `hostile_tests.blood` n'ont besoin de rien.

| Fichier | Ce qui est montré |
| --- | --- |
| `read_tests`, `write_tests` | même état et mêmes numéros que `git` ; 24 refus sans un octet changé |
| `move_tests`, `chance_tests` | mêmes versions qu'un `git rebase`, aussi sur des situations tirées au sort ; dix programmes à la fois |
| `studio_tests` | `studio sync` et `studio share` d'aujourd'hui, comparés sur douze situations et deux sortes de jeux |
| `cut_tests`, `power_tests` | arrêt avant chaque changement du disque, et coupure de courant |
| `race_tests` | le joueur sauve un fichier à chaque moment du travail |
| `web_tests` | un serveur de `git` sur `127.0.0.1`, avec ses pannes, par `curl` et par Blood |
| `hostile_tests` | paquets abîmés, versions faites pour écrire hors du jeu |
