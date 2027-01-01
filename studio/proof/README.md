# Le paquet `proof`

Construire, essayer et inspecter le studio, en Blood. Ni make, ni shell, ni Python. Le programme s'appelle par `build/studio proof`.

Première fois, sur une machine qui n'a que le compilateur :

```sh
cd studio && blood build --release proof.main --opt 2 -o ../build/bloodstudio-proof
../build/bloodstudio-proof build
```

| Commande | Ce qu'elle fait |
| --- | --- |
| `studio proof` | la liste des épreuves |
| `studio proof smoke`, `studio proof kits/new` | lancer une épreuve, ou une partie ; `--all` : toutes |
| `studio proof build [NOM…]` | construire les programmes de `build/` |
| `studio proof faults [NOM…]` | remettre chaque faute dans une copie : son épreuve doit la voir |
| `studio proof h0` | la recette sans réseau, écran, carte graphique ni interpréteur |
| `studio proof audit` | langages, programmes, bibliothèques, programmes lancés |
| `studio proof case FICHIER` | essayer un blocage et écrire son dossier |

`--json` donne la réponse pour un programme. Code de sortie : 0 tout va bien, 2 non. Tout est gardé dans `build/proofs/`.

## Les épreuves

Chaque partie tourne dans son propre programme et son propre dossier, une par cœur. Une partie qui plante ou qui dure plus de cinq minutes est ratée, les autres continuent. « Ignorée » veut dire qu'un contrôle n'a pas pu se faire (Lune absente, par exemple) : elle est comptée à part, jamais comme réussie. `--strict` la compte comme ratée.

Ajouter une épreuve : une fonction qui s'arrête avec `must`, une ligne dans `PROOFS`, `parts_of` et `do_part` (`proofs.blood`), et au moins une faute dans `faults.blood`. Un test refuse une épreuve sans faute.

Les tests de `blood test proof` lancent les parties courtes avec les sources du moment. `studio proof` prévient quand un programme de `build/` est plus vieux que ses sources, et dit lequel refaire. Ce n'est qu'un avis, même avec `--strict` : le compilateur ne réécrit pas un programme que le changement ne touche pas.

Le studio jugé est celui qui est à côté de ce programme, d'où qu'on l'appelle.

`convert` a besoin d'un faux Roblox : c'est `tests/cloud/witness`, en Blood, construit une fois dans `build/proofs/faux-roblox/`. Il n'écoute que sur `127.0.0.1`, avec une fausse clé. `judge` note les jeux sans le robot, puis avec un faux qui dit toujours la même chose ; les lignes de `studio next` y sont faites sans shell, et une forme inconnue est refusée.

| Ancien script | Épreuve |
| --- | --- |
| `tests/studio_smoke.sh` | `studio proof smoke --strict` |
| `tests/studio_kits.sh` | `studio proof kits --strict` |
| `tests/studio_game.sh` | `studio proof game --strict` |
| `tests/studio_context.sh` | `studio proof context --strict` (le script refaisait le studio d'abord : `studio proof build studio`) |
| `tests/studio_convert.sh` | `studio proof convert --strict` |
| `tests/studio_judge.sh` | `studio proof judge --strict` |

## L'audit

Il ne lit pas une liste écrite à la main. Il joue chaque commande du studio avec un témoin sous le nom de chaque programme de la machine, note qui lance quoi, puis recommence sans chaque programme étranger :

- **indispensable** : la commande s'arrête sans lui ;
- **change** : elle finit, avec une autre réponse ;
- **pas mesurable ici** : elle ne marchait déjà pas avec lui (Roblox n'est jamais appelé : adresse locale où personne n'écoute).

Les bibliothèques viennent du fichier ELF, lu en Blood. Le statut reste « migration partielle » tant qu'une seule chose non Blood sert, et « non prouvé » tant qu'une seule n'a pas été regardée. Une nouvelle commande du studio a besoin d'une ligne dans `commands.blood` ; sinon l'audit la dit « sans essai ».

Limite : un programme appelé par son chemin complet, hors de `build/`, n'est pas vu par les témoins. H0 le verrait, car il n'y est plus.

## H0

Le programme demande au système (`unshare`, `mount`) un espace sans réseau, sans `/dev`, sans `/run`, et couvre tous les dossiers de programmes ; seul `env` y reste. Puis il regarde de l'intérieur si c'est vrai avant de faire la recette. Si la machine refuse, la réponse est « partiel » et nomme ce qui n'est pas isolé.

## Un blocage

Un fichier texte, un mot puis son texte sur chaque ligne. Exemple : [cases/make-sans-ffmpeg.txt](cases/make-sans-ffmpeg.txt).

| Mot | Sens |
| --- | --- |
| `lot`, `cas` | le dossier `build/proofs/LOT/CAS/` : petites lettres, chiffres et `-` |
| `cible` | où c'est vrai : H0 calcul, H1 rendu CPU, Roblox… |
| `statut` | vérifiée, partielle, échec reproduit, bloquée par prérequis, non testée |
| `hypothese`, `contre` | ce que l'on croit, et ce qui le ferait changer |
| `temoin`, `essai` | une commande saine, une commande qui montre le défaut. Pas de shell ; `DOSSIER` est un dossier vide commun aux essais |
| `code`, `dit` | le code de sortie attendu de la commande juste au-dessus, et un texte qu'elle doit dire |
| `conclusion`, `suite` | la conclusion limitée, et la prochaine expérience |
| `programme`, `fichier`, `alternative`, `graine`, `dossier` | facultatifs : copié en `repro.blood`, copié dans `fixtures/`, autre voie essayée, graine, dossier de travail |

L'outil lance les commandes et écrit `results.json`, `README.md`, `logs/`. Il enlève des journaux le dossier personnel, le chemin du dépôt et les clés. Il baisse le statut quand les essais ne le permettent pas : « vérifiée » et « échec reproduit » demandent un témoin sain et un essai qui montre le défaut, tous deux vus.
