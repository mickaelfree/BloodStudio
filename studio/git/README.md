# git : garder et partager un jeu sans le programme `git`

`build/studio git`, le programme `build/bloodstudio-git`, lit et écrit un vrai dépôt Git, en Blood. Les versions faites ont les mêmes numéros que celles de `git`, et les deux programmes peuvent travailler dans le même dossier.

```sh
bash tools/build-tools.sh git
build/bloodstudio-git status JEU
build/bloodstudio-git commit JEU --message 'Un pont' maps src     # ces chemins seulement
build/bloodstudio-git update JEU                                  # recevoir et avancer
build/bloodstudio-git share JEU --message 'Un pont' maps src      # garder, placer après les autres, envoyer
```

`build/bloodstudio-git` seul donne la liste. Chaque réponse est une ligne de JSON. `--date '1700000000 +0100'` remplace l'horloge. Sortie 0, ou 2 si c'est refusé.

Quand deux personnes changent le même fichier, `share` réunit les lignes. S’il ne peut pas, rien ne bouge, et `message` dit où et quoi faire :

```sh
build/bloodstudio-git share JEU --message 'Un pont' --online maps/Carte.scene maps src    # aux lignes en conflit de ce fichier, celles en ligne gagnent
```

`update` et `share` rendent `state` et `message`, la phrase que montrent `studio sync` et `studio share` ; `why` et `path` disent ce qui gêne. `ok` est faux, et la sortie vaut 2, quand ce qui était demandé n'est pas fait : `share` n'a rien publié (`apart`, `offline`, `unsent`), ou `update` est gêné par un changement d'ici (`apart`, `blocked`). `message` dit alors comment continuer. Un jeu hors de Git, une branche sans adresse, ou `update` sans réseau restent `ok` : le jeu d'ici sert tel quel.

| `state` | Sens |
| --- | --- |
| `updated`, `same`, `ahead`, `sent` | fait, ou rien à faire |
| `alone` | la branche ne suit rien en ligne |
| `offline` | rien reçu ; `why` dit pourquoi, même si le serveur a répondu |
| `blocked` | un changement d'ici, gardé ou non, gêne `update` : rien n'a bougé |
| `apart` | gardé ici ; les deux côtés ont changé les mêmes lignes, ou un changement non gardé gêne : aucun fichier n'a bougé |
| `unsent` | gardé ici, pas envoyé |
| `not_git`, `not_covered`, `busy`, `broken`, `bad_ask`, `disk`, `refused` | arrêté avant de commencer |

## À plusieurs dans un jeu

`build/studio ensemble` seul donne la liste. Aucun de ces mots ne demande que le jeu soit dans Git.

```sh
build/studio ensemble parts JEU 'Rends la boutique moins chère, agrandis le volcan' --copies ../travail
build/studio ensemble join JEU ../travail/part1 ../travail/part2 --by chef            # juge et montre
build/studio ensemble join JEU ../travail/part1 ../travail/part2 --by chef --write    # réunit
```

| Mot | Effet |
| --- | --- |
| `who JEU` | qui est là : sa tâche, depuis quand, ce qu’il tient, son dernier changement et où |
| `take JEU ENDROIT… --by NOM [--task TEXTE] [--minutes 30]` | réserve des fichiers ou des dossiers (`maps/`), tous ou aucun. Pris par un autre : `held`, avec qui, pourquoi, et quand ce sera libre |
| `give JEU [ENDROIT…] --by NOM` | rend, tout sans endroit |
| `news JEU --by NOM [--read CHEMIN]… [--wait S]` | ce que les autres ont changé, depuis la dernière fois, dans ce que NOM lit ; `--read` s’ajoute et se retient. `--wait` attend qu’il y ait quelque chose à dire |
| `parts JEU 'PHRASE' [--most N] [--copies DOSSIER]` | coupe la phrase en parts sans aucun fichier commun, chacune avec ses fichiers et les parties qui la prouvent |
| `copy JEU DOSSIER --by NOM [--task TEXTE] [--only CHEMIN]…` | sa copie ; le jeu de ce moment reste dans sa `.studio/base/` |
| `join JEU COPIE… --by NOM [--write] [--side N:here]… [--anyway]` | réunit des copies, ou des branches d’ici par leur nom |

- Une réservation finit d’elle-même après `--minutes` sans travail de NOM : un agent tué n’arrête personne. Revenir après ne la rend pas.
- `studio change` respecte les réservations. Un éditeur de texte ne les voit pas.
- `parts` cherche les mots dans les noms des fichiers, puis dans ceux des objets. Deux morceaux de phrase qui touchent un même fichier sont une seule part. Un mot inconnu du jeu donne une part sans fichier et `unsure`.

`join`, dans l’ordre :

1. Chaque copie est jugée seule : `studio check`, puis ses parties. Celle qui casse ce qui marchait attend (`joined: false`, `breaks`), les autres continuent. `outside` dit ce qu’elle a changé hors de sa part.
2. Les fichiers sont réunis à trois. Lignes différentes : réunies, même quand elles se touchent (`near` les nomme, à relire). Même ligne d’une carte, d’une fiche, d’un écran ou de réglages : mot par mot, donc la place d’un mur de l’un et sa taille de l’autre. Deux ajouts au même endroit : les deux, s’ils n’ont pas le même nom. Une ligne de script changée par les deux est un désaccord.
3. Si la fiche a changé d’un côté, les deux fiches sont réunies et `studio game` refait ce qu’elle écrit : les fichiers venus d’elle ne se disputent pas.
4. L’ensemble est jugé dans un dossier à part. Ce qui ne casse qu’ensemble est dit, et rien n’est écrit sans `--anyway`.
5. Un désaccord montre les deux intentions (`before`, `here`, `there`, `who_here`, `who_there`) et ce que chaque choix casse (`breaks_here`, `breaks_there`, pour les six premiers). Rien n’est écrit tant qu’il en reste un sans `--side N:here` ou `--side N:there`.
6. Tout s’écrit en un seul changement de `studio change` : `studio undo JEU --by NOM` rend tout. Avec un `ops` plus ancien, les fichiers sont écrits un par un, sans annulation ; `event` vaut alors 0.

Après `--write`, la copie repart de ce qu’elle a donné : elle peut continuer et rejoindre encore. `join COPIE JEU` fait venir le jeu dans la copie. Plusieurs réunions en même temps passent à leur tour ; leurs copies sont jugées pendant qu’elles attendent.

Limites : un fichier renommé est un fichier effacé et un autre arrivé. Un désaccord sur un fichier qui n’est pas du texte, ou effacé d’un côté, se règle en entier. Un objet ajouté puis déplacé dans une copie peut recevoir un autre id dans le jeu. Le jugement vaut ce que valent les parties du jeu.

## Réunir les lignes

- À trois, comme `git rebase` : la version d'avant, celle d'ici, celle en ligne. Lignes différentes : réunies, mêmes octets et mêmes numéros de version que `git`. Mêmes lignes, ou lignes qui se touchent : conflit.
- Un conflit n'écrit jamais de marques (`<<<<<<<`) : le fichier reste celui d'ici.
- `troubles` donne chaque endroit : `path`, `what` (`lines`, `gone_online`, `gone_here`, `binary`, `kind`), `from` et `to`, comptés dans le fichier d'ici, `here` et `online`, les deux textes, coupés à 2 000 octets.
- Pour en sortir : `share` avec `--online CHEMIN` pour chaque fichier, puis refaire son changement et partager encore. Hors des lignes en conflit, tout est réuni comme d'habitude. Ce que le fichier était ici est copié dans `.git/bloodstudio-mine/` ; `why` donne le nom. `:/CHEMIN` part du haut du dépôt.
- Réunir des lignes ne prouve pas que le jeu marche : le rejouer (`build/studio play JEU`).
- `studio game` écrit dans `studio.made` les empreintes de ses fichiers. Deux fiches changées se réunissent, pas ces empreintes : `--online studio.made`, puis `studio game JEU`.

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

- Un mélange demandé autrement dans `.gitattributes` (`merge=union`, un programme) ou par `merge.renormalize` est refusé. `merge.conflictStyle` n'est pas lu.
- Un fichier renommé d'un côté et changé de l'autre est refusé. `git` devine le renommage.
- Un fichier local qui contient déjà ce qui arrive n'arrête pas `update`. `git` refuse.
- Une branche effacée en ligne n'est pas recréée : `offline`. `git push` la recrée.
- Les programmes de `.git/hooks` ne sont pas lancés. Un jeu que [`studio garde`](../garde/README.md) vérifie avant `git push` l'est aussi par `share` : une faute le garde ici, `unsent`. Vers un dossier qui a les siens, l'envoi est refusé.
- La date est écrite en temps universel (`+0000`), sauf `--date`.

## Limites

- Le mélange est comparé à `git` 2.43 ; une version qui change sa façon de comparer deux textes peut placer autrement des lignes répétées. Essayé sur Linux. Jamais contre un serveur en ligne.
- Un fichier de plus de 1 Gio est refusé. Un objet est lu en entier en mémoire, un paquet reçu aussi.
- Un éditeur qui garde un fichier ouvert et continue d'y écrire pendant l'échange écrit dans l'ancien ; un éditeur qui sauve par remplacement n'a pas ce défaut.
- Temps, 20 000 fichiers, 4 cœurs, gardé, reçu, réuni et envoyé vers un dossier, trois mesures : 1 fichier changé des deux côtés, 131 à 171 ms (`git` : 189 à 351 ms) ; 1 000 fichiers, 684 à 719 ms, une fois 3,5 s (`git` : 628 à 1 148 ms).
- Pas de `clone`, de changement de branche, ni de ménage (`gc`).

## Épreuves

`cd studio && blood test git`, après `make game-tools`. Le vrai `git` est témoin : s'il manque, chaque épreuve qui en a besoin le dit et n'est pas jouée. Celles de `power_tests.blood` et la dernière de `hostile_tests.blood` n'ont besoin de rien.

| Fichier | Ce qui est montré |
| --- | --- |
| `read_tests`, `write_tests` | même état et mêmes numéros que `git` ; 24 refus sans un octet changé |
| `move_tests`, `chance_tests` | mêmes versions qu'un `git rebase`, aussi sur des situations tirées au sort ; dix programmes à la fois |
| `blend_tests` | 2 400 textes à trois versions, les mêmes octets et les mêmes conflits que `git merge-file` et `git rebase` ; 681 fichiers réunis sur trois versions à la suite, mêmes numéros que `git rebase` |
| `game_tests` | deux personnes sur un vrai jeu : la carte, puis la fiche ; le jeu se joue encore |
| `studio_tests` | `studio sync` et `studio share` d'aujourd'hui, comparés sur douze situations et deux sortes de jeux |
| `cut_tests`, `power_tests` | arrêt avant chaque changement du disque, et coupure de courant |
| `race_tests` | le joueur sauve un fichier à chaque moment du travail |
| `several_tests`, `fuse.blood` | qui est là, réserver, prévenir ; des copies, des branches et deux fiches réunies, jugées et annulées ; les désaccords ; une phrase coupée en parts |
| `web_tests` | un serveur de `git` sur `127.0.0.1`, avec ses pannes, par `curl` et par Blood |
| `hostile_tests` | paquets abîmés, versions faites pour écrire hors du jeu |

`diff.blood` et `blend.blood` sont récrits en Blood d'après LibXDiff (LGPL-2.1 ou plus) et l'histogramme de JGit ([licence](LICENSE-histogram.txt)).
