# journal : toute commande s'annule

Un jeu a un seul journal, dans `.studio/`. Chaque commande de `studio` qui écrit dans le jeu y devient un événement : numéro, qui, ce qui a été demandé, pourquoi, chaque fichier avant et après.

```sh
build/studio theme games/Mine pirate --by mia --why "plus gai"
build/studio undo games/Mine                       # rend les mêmes octets ; redo les refait
build/studio undo games/Mine --by mia              # seulement ce que mia a fait
build/studio state games/Mine --since 6            # lines : « 7 · mia · theme pirate · 37 fichiers · « plus gai » »
build/studio point games/Mine "avant pirate"       # un nom pour ce moment
build/studio point games/Mine                      # la liste
build/studio point games/Mine diff "avant pirate"  # ce qui a changé, en clair ; un second nom compare deux repères
build/studio point games/Mine retour "avant pirate"
```

`STUDIO_BY=mia` dans l'environnement remplace `--by` partout.

## Ce qui est garanti

- Annuler puis refaire rend les mêmes octets, pour tous les fichiers du dossier sauf `build/`, les noms qui commencent par un point, les liens, et `studio.ids` (les identités, tenues par `studio/ops`).
- Ce qu'un éditeur, une main ou Git a écrit n'est jamais écrasé : `undo` et `point retour` refusent (`CONFLICT`), donnent la première ligne des deux versions et l'endroit où l'autre est gardée. Ce travail devient lui-même un événement, « un autre programme ». Pour un repère, `--under` passe outre, et `undo` rend alors ce qui était là.
- Deux commandes qui ont changé le même texte à des lignes différentes s'annulent l'une sans l'autre. Aux mêmes lignes, c'est refusé, avec qui et quand.
- Une commande tuée au milieu n'efface rien : la première commande qui suit, `check` compris, dit quels fichiers ont changé depuis son début, et les laisse. Si on veut le jeu d'avant, `studio undo JEU --arret` ; sans ce mot, `undo` montre la liste et ne rend rien. `redo` redonne ce qui était là.
- Une seule commande écrit à la fois dans un jeu. Une autre attend son tour, 45 secondes pour `change`, une minute pour les larges, puis `BUSY` avec qui travaille et à quoi.
- 64 Mio par jeu (`STUDIO_JOURNAL_OCTETS` pour changer). Au-delà, les plus vieux événements sont oubliés et `state` le dit ; le jeu d'aujourd'hui et les repères restent toujours. Un fichier de plus de 64 Mio n'est pas gardé.

## Brancher une commande

Tout ce qui passe par `studio` l'est déjà, en un seul endroit : `journaled`, dans `studio/forge/main.blood`. Un nouveau mot qui écrit dans un jeu s'ajoute dans `writes`, `words.blood`. Un programme lancé autrement :

```blood
let turn = journal.begin(root, journal.Who { by, asked: "peindre rouge", why })?
// … il écrit ce qu'il veut, comme il veut …
let _ = journal.end(move turn)?
```

Un outil qui n'est pas en Blood, un script, un éditeur d'images :

```sh
build/studio suivi games/Mine                      # avant
…                                                  # il écrit dans games/Mine
build/studio suivi games/Mine "peint dans Krita"   # après : un seul événement, undo le rend
```

Dépendance, en Blood : `Dep { name: "journal", caps: [.Fs, .Clock, .Env] }`. Lancé par une commande qui tient déjà le tour (`STUDIO_TOUR`), `begin` ne fait rien.

## Fichiers

| Dans `.studio/` | Contient |
| --- | --- |
| `state.json` | le dernier événement, ce qui peut être annulé et refait, l'empreinte de chaque fichier |
| `events/N.json` | un événement |
| `blobs/EMPREINTE` | un contenu, une seule fois |
| `points.json` | les repères |
| `dates` | dates et tailles vues, pour ne pas tout relire |
| `open.json` | seulement pendant une commande |
| `tour`, `state` | les deux verrous ; toujours dans cet ordre |

## Limites

- Hors du journal, sauf entre deux `suivi` : ce qui crée un dossier neuf (`new`, `import`, `game`, `variant`, `niveau` dans un dossier qui n'existe pas), `sync` et `share` (Git), les scripts écrits dans la fenêtre `desk`, et les programmes `build/bloodstudio-*` lancés à la main sans `studio`. Dans un jeu qui a déjà un journal, tout cela paraît comme « un autre programme ».
- Le tour est tenu pendant toute la commande. `fix` fait exception : il essaie sur une copie et ne le prend que pour écrire.
- Après une commande large sur le même fichier, `undo --by` d'un `change` plus ancien se juge par lignes, plus par objets.
- Si `studio` seul est tué (`kill -9` sur lui et pas sur son groupe), le programme qu'il a lancé continue un moment sans le verrou.
- Après une coupure de courant, un contenu peut manquer. Il est vérifié par son empreinte : `undo` refuse, il ne rend pas un faux fichier.

## Preuves

`blood test --timeout 120 journal`, avec `build/studio` et ses programmes à jour. Jeu d'essai fait puis jeté.

- Dix-neuf commandes, chacune faite, annulée, refaite deux fois : mêmes octets.
- Cent commandes tirées au sort, cent annulations : le jeu du départ ; cent reprises : le jeu de la fin.
- Dix agents à la fois, puis tout annulé et tout refait.
- Deux fenêtres reçoivent deux numéros (`.studio/number`) : leurs gestes ne se confondent plus (`ops/safe_tests.blood`).
- Une commande morte après chacun de ses fichiers, du premier à l'avant-dernier, puis une autre commande ; et un vrai `theme` tué au milieu.
- Un `change` demandé pendant un `theme` ; un fichier changé à la main ; un journal trop plein. Un jeu avec tous les kits, changé vingt fois et rendu : `ops/whole_tests.blood`.
- Le coût ajouté à une commande : le milieu de onze mesures sous 50 ms, écrit dans `build/journal-cout.txt`.
