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
| `studio proof version` | cette version est-elle bonne ? programmes, types, lint, essais de tous les paquets, épreuves ; une page |
| `studio proof build [NOM…]` | construire les programmes de `build/` |
| `studio proof faults [NOM…]` | remettre chaque faute dans une copie : son épreuve doit la voir |
| `studio proof h0` | la recette sans réseau, écran, carte graphique ni interpréteur |
| `studio proof helper NOM` | construire un outil des épreuves et dire son chemin : `probe`, `simplayer`, `convbench` |
| `studio proof audit` | langages, programmes, bibliothèques, programmes lancés |
| `studio proof case FICHIER` | essayer un blocage et écrire son dossier |

`--json` donne la réponse pour un programme. Code de sortie : 0 tout va bien, 2 non. Tout est gardé dans `build/proofs/`.

## Les épreuves

Chaque partie tourne dans son propre programme et son propre dossier, une par cœur. Une partie qui plante ou qui se bloque est ratée, les autres continuent. « Ignorée » veut dire qu'un contrôle n'a pas pu se faire (Lune absente, par exemple) : elle est comptée à part, jamais comme réussie. Le banc écrit alors « NON PROUVÉ », et rend 2 si rien d'autre n'a réussi. `--strict` la compte comme ratée.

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
| `tests/studio_roblox.sh` | `studio proof roblox --strict` |
| `tests/roblox/run.sh` | `studio proof places --strict` |
| `studio/rbxlx/verify.sh` | `studio proof graft --strict` |
| `tests/sim/run.sh`, `build.sh`, `play.sh` | `studio proof sim --strict` ; l'outil seul : `studio proof helper simplayer` |
| `tests/convert/run.sh`, `build.sh` | `studio proof bench --strict` ; `STUDIO_BENCH_COUNT=20000` pour plus de programmes ; l'outil seul : `studio proof helper convbench` |
| `tests/studio_models.sh` | `studio proof models --strict` |
| `tests/studio_assets.sh` | `studio proof assets --strict` ; `--probe` : `studio proof helper probe` |
| `tests/studio_find.sh` | `studio proof find --strict` ; ses pages d'images : `studio find MOT --images DOSSIER` |
| `tests/studio_stats.sh` | `studio proof stats --strict` |
| `tools/build-tools.sh` | `studio proof build`, ou `studio proof build robot judge` |

`garde` n'a pas de script d'avant : la clé gardée ne sert qu'à son propriétaire, rien ne part sans un oui à exactement cela, chaque commande s'annule, le journal raconte et n'écrase pas une main, ce qui ramerait est dit avec son script.

### Ce que vérifiait chaque script, et où c'est maintenant

| Script | Avant | Partie |
| --- | --- | --- |
| `studio_roblox` | la même vie par curl et par Blood avec TLS, 20 étapes | `roblox/life by curl`, `life by Blood` |
| | `check`, `lint`, `test` du client HTTPS ; `check`, `lint` du témoin | `roblox/https`, `roblox/witness` |
| `tests/roblox` | les 60 fichiers binaires et 61 fichiers XML de Roblox Studio, par les tests de `studio/compat` ; épreuve des outils ; 76 scénarios ; 500 fichiers abîmés | `places/public files`, `tools`, `scenarios 1-4`, `damaged 1-4` |
| `rbxlx/verify` | mêmes octets deux fois, même arbre, greffe `full` et `sparse`, greffe refaite, pour `All` et chaque jeu | `graft/same`, `full`, `sparse` × jeu |
| `tests/sim` | chaque partie deux fois, erreurs attendues, verdict | `sim/game NOM` |
| | arrêt du serveur ; `give` et `repeat` dans les deux moteurs ; 40 000 objets, 600 et 1 300 scripts | `sim/ends`, `given`, `limits` |
| `tests/convert` | corpus, profondeur, extraits, à la main, refusés, 2 000 inventés, 2 000 abîmés, 2 000 arbres, même sortie deux fois, vitesse | `bench/…`, une partie chacun, les grands en quatre |
| `studio_models` | chaque modèle deux fois, ni `OPEN` ni `PROBLEM`, dessiné, aucun numéro Roblox | `models/make NOM` |
| | mot faux nommé ; même contour et autre contour ; trois essais du véhicule | `models/mistakes told`, `drawings`, `vehicle …` |
| `studio_assets` | nombres de Rustudio ; vitesse ; clé, pannes, cache, mandataire, unions, jeu inchangé | `assets/numbers`, `speed`, `brought` |
| `studio_find` | la liste contre les fichiers, licences, une demande par chose | `find/list`, `asks 1-4` |
| | mots, rien d'inventé, chaque entrée dans un jeu, refus, dépôt de demain, images | `find/words`, `nothing invented`, `mixed`, `kits 1-4`, `models 1-4`, `refusals`, `tomorrow`, `pictures` |
| `studio_stats` | `blood test stats`, puis un jeu sans place | `stats/tests`, `no place yet` |

Plus sévère qu'avant : une étape que le juge dit « pas encore écrite » est ignorée, donc ratée avec `--strict` ; `studio find` compte aussi ce qu'il compare. `studio_models` refaisait ses deux programmes, l'épreuve prend ceux de `build/` : `studio proof build model_view scultab` d'abord après un changement.

Lune reste un témoin, comme curl : sans eux, la partie est ignorée et le dit. Les juges de `tests/convert/judge` et les scénarios de `tests/roblox` sont encore des scripts Lune.

## Une version

```sh
build/studio proof version                    # tout ; la page est aussi dans build/proofs/version/page.txt
build/studio proof version --depuis COMMIT    # COMMIT était vert : seulement ce que les changements touchent
build/studio proof version paquet/desk garde  # une partie, par le début des noms
build/studio proof version --minutes 3        # les plus courts d'abord, puis la page : elle dit ce qui n'a pas été joué
```

La page dit ROUGE, VERT SEUL (raté à côté des autres, réussi sans rien d'autre), PAS PROUVÉ et ce qui prend le temps. `--neuf` refait tout ; `--tout` ajoute les scripts de `tests/` et les essais en mode optimisé ; `--json` pour un programme. Sortie 0 sans rien de rouge, 2 sinon.

Chaque travail tourne dans une copie du dépôt, une par cœur, avec des programmes faits des sources du jour : deux `blood test` ne s'attendent plus, et `build/` n'est pas touché. Il laisse un relevé : sa réponse, et la somme de tout ce qu'il a lu. Linux date la première lecture de chaque fichier ; cette date est remise loin en arrière avant, et regardée après (`lane.blood`). Tant que rien de tout cela ne change, le travail est **repris** : une commande coupée continue donc où elle en était.

- Un programme compte par ses sources et non par ses octets. Le compilateur ouvre toutes les sources d'un espace : pour les essais d'un paquet, seules comptent celles de ses paquets, de ceux de ses essais, et de ceux que son texte nomme (un fichier nommé compte seul). Les essais d'un autre paquet ne comptent pas. Du paquet `proof`, que presque tous utilisent, seuls comptent les fichiers dont ils se servent vraiment ; pour une épreuve aussi, sauf si elle lance elle-même le programme des épreuves.
- Les essais d'un paquet vont par huit, ou par deux s'ils sont lourds : lancer un groupe coûte de deux à huit secondes.
- `--minutes N` : après ce temps, rien ne commence plus ; ce qui est commencé finit, et la page dit PAS FINI. Les durées viennent de la fois d'avant : la première fois, il dépasse.
- `--depuis` sert surtout à une machine neuve, sans relevés : ce qui ne peut pas lire un fichier changé est « non touché », compté à part et jamais dit vert.
- Un travail qui écrit dans les sources est rouge.
- Ce qui limite : le 2 janvier 2027, tout demande neuf heures d'un cœur, deux heures et demie sur quatre. Ce sont les essais eux-mêmes (`vm`, `theme`, `mcp`, `desk`), pas la compilation ni l'attente. Pour savoir vite : `--minutes`.
- Limites : un fichier cherché et absent ne laisse pas de trace ; ce qui vient d'ailleurs (Lune, curl, la police du système) n'est pas dans la somme ; un disque qui ne date pas les lectures ne reprend rien, et la page le dit.

## Lent n'est pas bloqué

Une commande n'est pas arrêtée par une horloge, qui compterait aussi le travail des autres programmes de la machine. Elle l'est (`work.blood`) :

- après trop de **travail** : le temps de processeur de la commande et de tout ce qu'elle a lancé, quinze minutes pour une commande, quarante pour une partie ;
- quand elle ne fait **plus rien** : moins d'un centième de cœur pendant trois minutes pour une commande, dix pour une partie.

La réponse dit lequel des deux, et le travail déjà fait. Dans une épreuve, `ask`, `good`, `working` et `finished` comptent ainsi ; `run` et `start` gardent leurs secondes, pour un petit programme qui répond tout de suite.

Un travail long qui doit donner deux fois les mêmes octets se coupe en deux parties jumelles, lancées ensemble, que `runner.blood` compare (`TWINS`).

## Ensemble sur une machine

`--all`, `h0`, `audit` et `faults` peuvent tourner en même temps : ils se partagent les cœurs par des verrous dans `build/proofs/apart/cores/`, et une partie qui mesure un temps attend d'avoir la machine pour elle. Un outil que plusieurs parties demandent est construit une fois, sous la somme de ses sources. `--all` dit la partie la plus longue ; au-delà de trente secondes, la couper.

## L'audit

Il ne lit pas une liste écrite à la main. Il joue chaque commande du studio avec un témoin sous le nom de chaque programme de la machine, note qui lance quoi, puis recommence sans chaque programme étranger (sauf si la commande refusait déjà avec tout : retirer une chose n'y dirait rien) :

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
