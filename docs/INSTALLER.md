# Installer Blood Studio : un dossier à copier

Une archive, sans rien installer d'autre. Elle fait un jeu depuis une fiche, le joue, le note et rend ses images, ses sons et sa vidéo sur un Linux où il n'y a ni écran, ni réseau, ni shell.

Il faut un Linux x86-64 avec la bibliothèque C du système (glibc) 2.38 ou plus récente : Ubuntu 24.04, Debian 13, Fedora 39, Arch. Rien n'est publié : l'archive se fabrique depuis le dépôt.

## S'en servir

```sh
tar xzf BloodStudio-linux-x86_64.tar.gz
BloodStudio/studio game                                  # montre une fiche
BloodStudio/studio pack try BloodStudio/examples/fiches/RoyaumeMine.fiche MonJeu
```

`studio` s'appelle de partout, aussi par un lien. Le dossier se copie tel quel et ne s'écrit jamais lui-même. Le jeu est dans `MonJeu/`, ce qui est rendu dans `MonJeu/build/`.

Sans `tar` : `bloodstudio-pack open ARCHIVE DOSSIER` ouvre l'archive. Il vérifie tout avant d'écrire, et dit dans `cannot_start` les programmes que cette machine ne sait pas démarrer, avec la raison.

| Commande | Ce qu'elle fait |
| --- | --- |
| `studio pack make [ARCHIVE]` | depuis le dépôt construit : l'archive, dans `build/dist/`. Mêmes programmes, mêmes octets. |
| `studio pack open ARCHIVE DOSSIER` | l'ouvre ; coupée, la même commande continue. Ne remplace jamais un fichier changé. |
| `studio pack check [DOSSIER]` | rien n'a changé depuis l'ouverture ? |
| `studio pack try FICHE DOSSIER` | le jeu entier : `game`, `play`, `note`, `make` |
| `studio pack prove ARCHIVE [--json]` | la preuve, environ une minute |

Code de sortie : 0 tout va bien, 2 non, avec une phrase.

## Coupé au milieu

`pack try` écrit chaque étape finie dans `build/pack.json`, avec l'empreinte de ce qu'elle a lu et de ce qu'elle a rendu. La même commande garde les étapes encore vraies et refait les autres. Une étape coupée repart de son début. Une source changée, un fichier rendu abîmé ou un autre Blood Studio font refaire ce qui en dépend. Deux `pack try` sur le même jeu : le second s'arrête et le dit. La progression sort ligne par ligne sur la sortie d'erreur, le résultat en JSON sur la sortie.

À côté du jeu reste un petit fichier `.NOM.lock`, vide : il sert à ce verrou.

## La preuve

`studio pack prove` fabrique un disque vide avec l'archive, la bibliothèque C, `/proc` et cinq périphériques (`null`, `zero`, `full`, `random`, `urandom`), puis en fait le disque entier du programme, sans réseau. Il regarde de l'intérieur que c'est vrai, coupe l'ouverture et la reprend, fait un jeu, le refait en le coupant pendant `make`, compare les deux octet pour octet, relit chaque image du film, et essaie chaque commande du studio. Celles qui demandent un programme étranger sont refaites dehors avec ce seul programme. Si le système refuse un monde à part, la réponse est « non prouvé ».

`blood test pack` fait la même chose sur l'archive du moment. Il écrit `SKIPPED` si les programmes ne sont pas construits ou si le monde à part est refusé : ce n'est pas une réussite.

## Ce qui manque pour dire « 100 % Blood »

Statut : **migration partielle**. Dans le monde vide, chaque ligne s'arrête avec une phrase qui nomme ce qui manque ; avec ce seul ajout, elle repart. C'est le test de chaque exception.

| Fonction | Demande | Pour s'en passer |
| --- | --- | --- |
| `vfx`, et l'image d'une attaque dans `find --images` | `sh` | donner l'entrée au programme directement |
| `ui --film` | `/usr/bin/env`, par son chemin entier | `env` tout court : l'archive a le sien |
| `film` | pango, cairo, EGL ; `ffmpeg` pour la vidéo | tâche `film-blood` |
| `texture` | EGL et epoxy, même sans carte graphique | ne charger la carte que si on la demande, comme `vfx` |
| `test` | `blood` et `clang` | le compilateur n'est pas dans l'archive |
| `sync`, `share`, pour un jeu dans Git | `git` | à écrire |
| `pull`, `push`, `versions`, `rollback`, `stats` | `curl`, et `sh` pour envoyer | `STUDIO_HTTPS=…/build/bloodstudio-https`, client en Blood jeune et non audité : au propriétaire de choisir. `stats` ne le connaît pas encore. |
| `compat`, `proof` | les sources du dépôt | restent dans le dépôt |

`replay`, `desk`, `variant`, `plugin` et `ways` sont des places réservées.

Ce que la preuve ne voit pas :

- `anim`, `model`, `vfx`, `film` et `texture` contiennent du C (`gl.c`, pour la carte graphique). Les trois premiers marchent sans carte, mais ce C est dedans. `studio proof audit` le dit, dans le dépôt.
- La bibliothèque C du système, son chargeur et le noyau Linux restent nécessaires.
- Rien ici n'a parlé à Roblox : avec `curl`, les commandes vont jusqu'à « Roblox est injoignable ».

## Dans l'archive

| | |
| --- | --- |
| `studio` | la porte : elle dit ce qui manque, puis lance `build/studio` |
| `build/` | les programmes, et les polices des écrans |
| `bin/` | `env`, `cp` et `pwd` en Blood, pris seulement si le système n'a pas les siens |
| `kits/`, `styles-jeu/`, `examples/`, `games/` | les kits sans leurs essais, les styles, les modèles, des fiches et des mondes |
| `sources/`, `licences/` | les sources des programmes et les licences |
| `SHA256SUMS` | chaque fichier ; `sha256sum -c SHA256SUMS` le lit aussi |

La machine Luau officielle, en C++, n'y est pas. `bloodstudio-vm`, en Blood, porte aussi le nom `bloodstudio-luau` : `robot`, `ux`, `note` et `ui --film` la prennent sans le savoir.

Un nouveau programme `build/bloodstudio-NOM` entre seul dans l'archive s'il est fait par Blood. `studio pack make` nomme ceux qu'il laisse, et pourquoi.
