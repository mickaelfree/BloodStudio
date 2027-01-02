# Installer Blood Studio

[Sommaire](../README.md#toutes-les-pages)

Une archive de 66 Mo, à ouvrir et à lancer. Elle fait un jeu depuis une fiche, le joue, le note, l'ouvre dans sa fenêtre et rend ses images, ses sons et sa vidéo. Il n'y a rien d'autre à installer.

**L'archive n'est publiée nulle part pour l'instant.** Elle se fabrique depuis le dépôt : [Fabriquer l'archive](#fabriquer-larchive). Chaque parcours commence quand tu as le fichier.

| Ton ordinateur | Parcours | Essayé |
| --- | --- | --- |
| Ubuntu 24.04, Debian 13, Fedora 39, Arch, ou plus récent, x86-64 | [Linux](#linux) | Ubuntu 24.04 neuf et vide : oui. Les autres : non |
| Windows 11, ou 10 à jour | [Windows](#windows) | le côté Ubuntu : oui. Sur un vrai Windows : **non** |
| Mac à puce Apple | [Mac](#mac) | l'archive arm64, par émulation : voir plus bas. Sur un vrai Mac : **non** |

## Linux

```sh
tar xzf BloodStudio-linux-x86_64.tar.gz
BloodStudio/studio doctor
BloodStudio/studio game BloodStudio/examples/fiches/RoyaumeMine.fiche MonJeu
BloodStudio/studio desk MonJeu
```

Une seconde pour ouvrir l'archive, une seconde pour faire le jeu. Pour Roblox Studio : `MonJeu/build/RoyaumeMine.rbxlx`.

Il faut la bibliothèque C du système (glibc) 2.38 ou plus récente, et un processeur x86-64 d'après 2013 (Intel Haswell, AMD Zen) : c'est ce que demande Blood. Ubuntu 22.04 est trop vieux.

`studio` s'appelle de partout, aussi par un lien. Le dossier se copie tel quel et ne s'écrit jamais lui-même. Le jeu est dans `MonJeu/`, ce qui est rendu dans `MonJeu/build/`.

## Windows

Roblox Studio reste dans Windows ; Blood Studio tourne à côté, dans l'Ubuntu de Windows (WSL2).

**1.** Mets l'archive et [`installer.ps1`](../tools/windows/installer.ps1) dans le même dossier. Lis le script : il ne fait qu'ouvrir Ubuntu et y poser l'archive. Dans ce dossier, clic droit, « Ouvrir dans le Terminal » :

```powershell
powershell -ExecutionPolicy Bypass -File installer.ps1 BloodStudio-linux-x86_64.tar.gz
```

La première fois, il installe Ubuntu 24.04 : Windows demande ton accord, parfois un redémarrage, puis Ubuntu demande un nom et un mot de passe. Relance alors la même ligne. À la main, sans script : `wsl --install -d Ubuntu-24.04`, puis le parcours Linux.

**2.** Ouvre « Ubuntu-24.04 » dans le menu Démarrer :

```sh
BloodStudio/studio game BloodStudio/examples/fiches/RoyaumeMine.fiche MonJeu
BloodStudio/studio desk MonJeu
```

La fenêtre arrive sur le bureau de Windows par WSLg, qui vient avec WSL. Si elle ne s'ouvre pas, dans PowerShell : `wsl --update; wsl --shutdown`, puis rouvre Ubuntu.

**3.** Dans Roblox Studio, « Ouvrir un fichier », et colle ce chemin avec ton nom d'Ubuntu à la place de `TOI` :

```text
\\wsl.localhost\Ubuntu-24.04\home\TOI\MonJeu\build\RoyaumeMine.rbxlx
```

Ou depuis Ubuntu, `explorer.exe MonJeu/build` ouvre ce dossier dans Windows. Garde les jeux dans Ubuntu (`~`), pas dans `/mnt/c` : les lectures y sont beaucoup plus lentes.

**4.** Pour que chaque changement arrive dans Roblox Studio ouvert, avec le plugin Rojo ([`studio lien`](../studio/lien/README.md)) :

```sh
BloodStudio/studio lien MonJeu
```

Colle l'adresse donnée, `127.0.0.1:34872/CLÉ`, telle quelle. WSL2 passe les ports de son `127.0.0.1` à celui de Windows : rien à ouvrir dans le pare-feu. Ne mets pas l'adresse de la machine Ubuntu (`172.…`) : `lien` n'écoute que sur `127.0.0.1` et refuse toute autre adresse. Si rien ne répond, regarde que `%UserProfile%\.wslconfig` ne contient pas `localhostForwarding=false`.

| Windows | Essayé ? |
| --- | --- |
| l'archive, le jeu et la fenêtre dans un Ubuntu 24.04 vide, avec un écran X11 sans mot de passe comme celui de WSLg | oui |
| `studio lien` dans une machine au réseau séparé, joint par un relais de `127.0.0.1` à `127.0.0.1` | oui : répond avec la clé ; par une autre adresse, refuse |
| `installer.ps1` avec PowerShell 7 sous Linux et un faux `wsl` | oui |
| `installer.ps1` dans Windows PowerShell 5.1, le vrai `wsl --install`, WSLg, `\\wsl.localhost`, Roblox Studio et son plugin | **non** |

## Mac

Il faut une petite machine Linux dans le Mac. La plus simple est [Multipass](https://canonical.com/multipass) :

```sh
multipass launch 24.04 --name studio --cpus 4 --memory 4G --disk 15G
multipass transfer BloodStudio-linux-aarch64.tar.gz studio:
multipass exec studio -- tar xzf BloodStudio-linux-aarch64.tar.gz
multipass exec studio -- BloodStudio/studio game BloodStudio/examples/fiches/RoyaumeMine.fiche MonJeu
multipass transfer studio:MonJeu/build/RoyaumeMine.rbxlx .
```

Ouvre ce dernier fichier dans Roblox Studio. Cette machine n'a pas d'écran : tout marche sauf `studio desk`, la fenêtre. Pour l'avoir, il faut un Ubuntu 24.04 arm64 avec son bureau, dans [UTM](https://mac.getutm.app), puis le parcours Linux avec l'archive `aarch64`.

Aucune de ces lignes `multipass` n'a été essayée sur un Mac. L'archive `aarch64`, elle, a été faite et essayée par émulation (`qemu-aarch64`) dans un Ubuntu 24.04 arm64 vide : elle s'ouvre, fait et joue un jeu, et la place Roblox est la même, octet pour octet, que sur x86-64. Une icône, une miniature et trois sons aussi. `studio make` entier n'y a pas fini : l'émulation est une quinzaine de fois plus lente, et la vidéo y dépasse le temps permis. La vidéo, les grandes miniatures et `studio pack prove` ne sont donc pas prouvés sur arm64.

`studio lien` dans cette machine n'est joignable que par un tunnel vers son `127.0.0.1` (`ssh -L 34872:127.0.0.1:34872 ubuntu@ADRESSE`) ; non essayé.

## Ce qui manque à ta machine

`studio doctor` le dit, avec ce que cela empêche et la ligne à copier. Sur un Ubuntu vide, le jeu, les images, les sons et la vidéo marchent déjà ; il manque par exemple :

```text
curl
  sans lui : ce qui parle à Roblox (studio pull, push, versions, rollback, stats, envoi)
  à copier :
    sudo apt-get update && sudo apt-get install -y ca-certificates curl
```

Code de sortie : 0 si un jeu se fait et se joue ici, 2 si le studio lui-même n'est pas entier. `--json` pour un programme. Hors d'Ubuntu et de Debian, il donne le nom du paquet sous Ubuntu, sans inventer la ligne.

## Mettre à jour

**L'archive.** Tes jeux sont à côté, pas dedans : ils ne bougent pas.

```sh
mv BloodStudio BloodStudio.ancien
tar xzf BloodStudio-linux-x86_64.tar.gz
```

Puis, pour un jeu fait par une fiche, `BloodStudio/studio game MonJeu` le refait avec les corrections et garde ce que tu as changé à la main.

**Une copie du dépôt.** Dans son dossier :

```sh une fois
git pull
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

34 secondes après un petit changement, sur quatre cœurs. Si un paquet commun a changé, jusqu'au temps de la première fois, environ huit minutes. `bash tools/cloud-setup.sh` n'est à refaire que si `blood --version` ne dit plus la version que `studio/workspace.blood` demande.

## Ce que l'installation coûte

Ubuntu 24.04 vide, quatre cœurs, le 1er janvier 2027. Le téléchargement dépend de ta ligne.

| | Depuis le dépôt | Avec l'archive |
| --- | --- | --- |
| Paquets d'Ubuntu | 475, soit 337 Mo à prendre, 1 330 Mo posés | aucun |
| À prendre en plus | le dépôt, Blood, Luau, Rojo et Lune | 66 Mo |
| Construire | 7 min 47 s | rien |
| Ouvrir | | 1 s |
| Place en tout | environ 3 Go | 125 Mo |
| Puis un jeu fait | 1 s | 1 s |

## Fabriquer l'archive

Dans une copie du dépôt, avec `clang`, `lld`, `curl`, `make` et le compilateur Blood (`bash tools/install-blood.sh`) :

```sh
make archive
build/studio pack prove build/dist/BloodStudio-linux-x86_64.tar.gz
```

`make archive` ne fait que ce qui entre dans l'archive : ni GTK, ni ffmpeg, ni Rojo, ni la machine Luau en C++. Sur un Ubuntu 24.04 neuf : 99 Mo de paquets, puis 8 min 36 s sur quatre cœurs déjà occupés. L'archive est pour le processeur de la machine qui la fait.

Sur GitHub, à la main seulement : onglet Actions, « Archive », « Run workflow ». La recette ([`archive.yml`](../.github/workflows/archive.yml)) fait et prouve les deux archives, x86-64 et arm64, et les garde avec son essai. Elle ne publie rien. GitHub ne montre ce bouton qu'une fois la recette dans la branche principale. Elle n'a pas encore tourné.

## Ce que Blood sait viser

Blood 0.0.29, essayé depuis Linux x86-64 le 1er janvier 2027 (`blood build --target CIBLE`).

| Cible | Un petit programme | Les programmes du studio |
| --- | --- | --- |
| Linux x86-64 | fait, lancé | l'archive, prouvée |
| Linux arm64 | fait, lancé par `qemu-aarch64` | l'archive, lancée par `qemu-aarch64` : un jeu fait et joué, pas la vidéo |
| Linux x86-64, musl | fait, lancé ; un seul fichier sans glibc | pas essayé |
| Linux arm64, musl | compilé ; il manque ici la musl d'arm64 pour l'assembler | pas essayé |
| macOS arm64 | compilé ; l'assemblage demande l'outil et les bibliothèques d'Apple | `studio`, `desk`, `vm`, `lien`, `pack` : compilés, pas assemblés |
| macOS x86-64 | pareil | pas essayé |
| Windows x86-64 | compilé ; l'assemblage demande `ucrt.lib` et les bibliothèques de Microsoft | les cinq mêmes : compilés, pas assemblés |
| Windows arm64 | pareil | pas essayé |
| WebAssembly (WASI) | fait, pas lancé | pas essayé |

« Compilé » : `--emit ir` réussit, donc types et appels passent pour cette cible. Blood publie son compilateur pour Linux x86-64, Linux arm64, macOS arm64 et Windows x86-64, qu'il dit expérimental ; rien pour les Mac Intel.

Pour un vrai studio de Mac ou de Windows, il reste : 61 fichiers de `studio/` qui lisent `/proc/self/exe` pour se retrouver, la fenêtre qui parle à X11, et `prctl`, `execve`, `unshare` dans `forge`, `plugin` et `pack`. Un Mac ou une machine macOS de GitHub peut assembler ; c'est une tâche à part.

## Les commandes de l'archive

Sans `tar` : `bloodstudio-pack open ARCHIVE DOSSIER` ouvre l'archive. Il vérifie tout avant d'écrire, et dit dans `cannot_start` les programmes que cette machine ne sait pas démarrer, avec la raison.

| Commande | Ce qu'elle fait |
| --- | --- |
| `studio pack make [ARCHIVE]` | depuis le dépôt construit : l'archive, dans `build/dist/`. Mêmes programmes, mêmes octets. |
| `studio pack open ARCHIVE DOSSIER` | l'ouvre ; coupée, la même commande continue. Ne remplace jamais un fichier changé. |
| `studio pack check [DOSSIER]` | rien n'a changé depuis l'ouverture ? |
| `studio pack try FICHE DOSSIER` | le jeu entier : `game`, `play`, `note`, `make` |
| `studio pack prove ARCHIVE [--json]` | la preuve, environ cinq minutes |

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
| `test` | `blood` et `clang` | le compilateur n'est pas dans l'archive |
| `sync`, `share`, pour un jeu dans Git | rien : `bloodstudio-git` prend la place de `git` quand il manque ; `ssh` et les mots de passe gardés par git non couverts | fait |
| `pull`, `push`, `versions`, `rollback`, `stats` | `curl`, et `sh` pour envoyer | `STUDIO_HTTPS=…/build/bloodstudio-https`, client en Blood jeune et non audité : au propriétaire de choisir. |
| `plugin add`, `plugin run` | `blood` | l'outil ajouté se construit sur place |
| `compat`, `proof` | les sources du dépôt | restent dans le dépôt |

Ce que la preuve ne voit pas :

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
