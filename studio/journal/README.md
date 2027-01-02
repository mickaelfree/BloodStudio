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
- Ce qu'une main ou un autre programme écrit pendant une commande n'est pas à elle : c'est un événement à part, « un autre programme », et `undo` de la commande n'y touche pas. Il s'annule seul par `studio undo JEU --by main`, et `redo --by main` le refait ; un `undo` sans nom ne le prend jamais. Si quelqu'un signe déjà `main`, ce nom reste le sien, et la main s'appelle `une-main`. Sur le même fichier : ce que la main avait mis avant que la commande écrive par-dessus est gardé, et `undo` le rend ; ce qu'elle met après reste, et `undo` refuse (`CONFLICT`) ; `undo --reste` rend les autres fichiers, laisse ceux-là et les nomme (`left`).
- Une commande tuée au milieu se remet toute seule : la première commande qui suit, `check` compris, rend les fichiers que la commande avait écrits et que personne n'a touchés depuis, et le dit. Le reste ne bouge pas, et il est nommé. Ce que personne n'a noté ne revient que si on le demande : `studio undo JEU --arret` ; sans ce mot, `undo` montre la liste et ne rend rien, et `redo` redonne ce qui était là.
- Un programme resté en vie après la mort de sa commande ne peut plus écrire dans le jeu : son tour est fini, son écriture est refusée.
- Une seule commande écrit à la fois dans un jeu. Une autre attend son tour, 45 secondes pour `change`, une minute pour les larges, puis `BUSY` avec qui travaille et à quoi.
- 64 Mio par jeu (`STUDIO_JOURNAL_OCTETS` pour changer). Au-delà, les plus vieux événements sont oubliés et `state` le dit ; le jeu d'aujourd'hui et les repères restent toujours. Un fichier de plus de 64 Mio n'est pas gardé.

## Brancher une commande

Tout ce qui passe par `studio` l'est déjà, en un seul endroit : `journaled`, dans `studio/forge/main.blood`. Un nouveau mot qui écrit dans un jeu s'ajoute dans `writes`, `words.blood`. Un programme lancé autrement :

```blood
let turn = journal.begin(root, journal.Who { by, asked: "peindre rouge", why })?
// … il écrit ce qu'il veut, comme il veut …
let _ = journal.end(move turn)?
```

Pour que le journal sache lesquels de ces fichiers sont à lui, la partie qui écrit se met sous le stylo : `provide { noted.Pen(turn.pen()) } { … }`. Un programme lancé par `studio` fait de même dans son `main` : `provide { noted.Pen(noted.mine()) } { … }`, et ajoute son nom à `WITH_A_PEN` (`noted/noted.blood`) une fois que « each command notes every file… » le prouve. Il continue d'écrire avec `std.sys.Fs`, sans rien changer.

Sans le stylo, personne ne sait qui a écrit : l'événement nomme ces fichiers (`unseen`), `undo` les montre et refuse (`NOT_SEEN`), et `undo --arret` rend tout. C'est le cas de `model … edit` (le programme `sculta-blood`).

Un outil qui n'est pas en Blood, un script, un éditeur d'images :

```sh
build/studio suivi games/Mine                      # avant
…                                                  # il écrit dans games/Mine
build/studio suivi games/Mine "peint dans Krita" --fichier images   # après : un seul événement, undo le rend
```

Un tel outil ne note rien. `--fichier`, autant de fois qu'il faut, dit quels fichiers ou dossiers sont à lui ; ce qui a changé d'autre est alors à la main. Sans lui, la réponse nomme chaque fichier que personne n'a vu écrire, et `undo` refuse (`NOT_SEEN`) en les nommant, jusqu'à `undo --arret`.

Dépendance, en Blood : `Dep { name: "journal", caps: [.Fs, .Clock, .Env] }`. Lancé par une commande qui tient déjà le tour (`STUDIO_TOUR`), `begin` ne fait rien.

## Qui a écrit : les notes

Pendant une commande, `.studio/notes-…` reçoit une ligne avant chaque écriture, remplacement, déplacement ou retrait dans le jeu : le chemin, l'empreinte de ce qui était là, celle de ce qui vient. Les deux contenus sont d'abord dans `blobs/`. À la fin, pour chaque fichier : l'empreinte du disque est une des siennes, il est à la commande ; sinon il est à quelqu'un d'autre.

Ce qui a été comparé :

| Moyen | Pourquoi oui ou non |
| --- | --- |
| Une couche entre le programme et le disque (`noted.Pen`), choisie | Blood passe toute écriture par le service `std.sys.Fs`. Une ligne dans chaque `main` suffit, les 300 écritures du studio restent comme elles sont, et une nouvelle est notée sans y penser |
| Une fonction `écrire` à appeler partout | 300 lignes à changer dans 25 dossiers, et un oubli ne se voit pas |
| La commande travaille sur une copie du jeu, fondue à la fin | Rien à noter, mais les réponses, les chemins et les jeux voisins (`ways`, `variant`) montreraient la copie, et chaque commande la paierait |
| Surveiller le dossier depuis le système (inotify, fanotify) | Dit qu'un fichier a changé, pas qui ; en perd quand il y en a trop ; propre à Linux |

L'idée vient de SQLite et de Git : écrire ce qu'on va faire avant de le faire, et nommer un contenu par son empreinte. Aucun code n'en vient.

- Chaque écriture prend le verrou des notes, de la ligne jusqu'au fichier en place. Qui ferme les notes sait donc que personne n'est entre les deux.
- Un fichier ouvert pour être écrit morceau par morceau est noté sans empreinte : il est à la commande, et ne revient pas seul après un arrêt.
- Un `undo` ou un `redo` de commande entière écrit toutes ses notes avant son premier fichier : arrêté, il se défait.

## Fichiers

| Dans `.studio/` | Contient |
| --- | --- |
| `state.json` | le dernier événement, ce qui peut être annulé et refait, l'empreinte de chaque fichier |
| `events/N.json` | un événement |
| `blobs/EMPREINTE` | un contenu, une seule fois |
| `points.json` | les repères |
| `dates` | dates et tailles vues, pour ne pas tout relire |
| `open.json` | seulement pendant une commande |
| `notes-…` | seulement pendant une commande : ce que ses programmes écrivent |
| `tenu-…` | la dernière réponse de `note`, `next` et `pret`, tant que rien ne change (`studio/tenu`) |
| `tour`, `state` | les deux verrous ; toujours dans cet ordre |

## Limites

- Un programme de `build/` lancé sans `studio` n'a pas de tour : ce qu'il écrit paraît comme « un autre programme ». Ceux qui écrivent des sources et n'ont pas de mot dans `studio` : `bloodstudio-maillage`, `bloodstudio-contenus`. `rig suivre`, `veille` et `watch` suivent un fichier pendant des heures et ne tiennent pas le tour.
- Hors du journal, sauf entre deux `suivi` : ce qui crée un dossier neuf (`new`, `import`, `game`, `variant`, `niveau` dans un dossier qui n'existe pas), `sync` et `share` (Git), les scripts écrits dans la fenêtre `desk`, et les programmes `build/bloodstudio-*` lancés à la main sans `studio`. Dans un jeu qui a déjà un journal, tout cela paraît comme « un autre programme ».
- Le tour est tenu pendant toute la commande. `fix` fait exception : il essaie sur une copie et ne le prend que pour écrire.
- Après une commande large sur le même fichier, `undo --by` d'un `change` plus ancien se juge par lignes, plus par objets.
- Une main qui écrit dans le même fichier entre la lecture de l'ancien contenu et son remplacement, quelques microsecondes, n'est pas vue.
- Tous les programmes de `build/` viennent de la même version : un `studio` neuf avec un ancien `bloodstudio-theme` compterait le travail de celui-ci comme celui d'une main. `make game-tools` les refait tous.
- Un programme étranger (`git`, `ffmpeg`…) qui écrirait dans les sources du jeu pendant une commande serait compté comme une main. Aucune des vingt commandes éprouvées n'en a.
- Après une coupure de courant, un contenu peut manquer. Il est vérifié par son empreinte : `undo` refuse, il ne rend pas un faux fichier.

## Preuves

`blood test --timeout 120 journal`, avec `build/studio` et ses programmes à jour. Jeu d'essai fait puis jeté.

- Dix-neuf commandes, chacune faite, annulée, refaite deux fois : mêmes octets.
- Cent commandes tirées au sort, cent annulations : le jeu du départ ; cent reprises : le jeu de la fin.
- Dix agents à la fois, puis tout annulé et tout refait.
- Deux fenêtres reçoivent deux numéros (`.studio/number`) : leurs gestes ne se confondent plus (`ops/safe_tests.blood`).
- Une commande sans stylo morte après chacun de ses fichiers, puis une autre commande ; et un vrai `theme` tué au milieu.
- Un vrai `theme` arrêté à vingt moments, du premier au trente-huitième fichier, avec une main avant, pendant et après, et sur un de ses fichiers : chaque octet de la main reste, le reste du jeu est celui d'avant.
- Une main qui écrit quarante-deux fichiers pendant un `theme` ; quatre agents et une main pendant un `theme`, chacun annulé et refait seul, puis tous.
- Vingt commandes, retenues avant leur première écriture pendant qu'une main écrit un fichier : ce fichier, et lui seul, est à la main.
- Le balayage, `sweep_tests.blood` : onze autres commandes, une par une ; ce que le disque dit qu'elles ont changé est un événement à leur nom, sinon l'épreuve nomme celle qui échappe au journal. Sans épreuve : `ux --fix --write`, `reprise parties --write`, `rig revenir --write`.
- Ce que les notes ajoutent à un `theme` : moins d'un vingtième, écrit dans `build/journal-stylo.txt`.
- Un `change` demandé pendant un `theme` ; un fichier changé à la main ; un journal trop plein. Un jeu avec tous les kits, changé vingt fois et rendu : `ops/whole_tests.blood`.
- Le coût ajouté à une commande : le milieu de onze mesures sous 50 ms, écrit dans `build/journal-cout.txt`.
