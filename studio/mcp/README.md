# mcp : piloter le studio avec n'importe quelle IA

`build/studio mcp` est un serveur [MCP](https://modelcontextprotocol.io) sur l'entrée et la sortie standard, écrit en Blood. Il n'a besoin ni de Node, ni du réseau, ni d'un écran. Il lance les programmes du studio : mêmes mots et même réponse que la ligne de commande.

## Demander en mots

```sh
build/studio aide "mon boss est trop dur"    # trois commandes à copier, et ce que chacune change
build/studio aide "make it rain at night"    # en anglais aussi, et avec des fautes
build/studio aide theme                      # tout ce que fait une commande
build/studio aide                            # la liste ; --en en anglais, --json pour un programme
build/studio                                 # l'état du dossier, et quoi faire maintenant
```

Une IA fait la même demande par `capabilities` avec `words` : la réponse nomme l'outil et son groupe. Dans la fenêtre : Ctrl K, puis « Demander au studio ».

Depuis le dossier d'un jeu, `aide` commence par la ligne à changer quand la demande nomme une chose du jeu : « mon boss est trop dur » donne `studio.fiche:16   boss Roi Slime vie 300 …`, ou la vie et les dégâts du boss dans les réglages d'un jeu reçu. `context` fait de même avant les scripts à lire ([`forge/levers.blood`](../forge/levers.blood)). Par MCP : `change`, dans la réponse de `capabilities` avec `words`, quand la session est gardée à un jeu.

Une seule liste, `commands.blood` : chaque ligne nomme son outil dans `registry.blood`, d'où vient ce qu'elle change. L'aide, la recherche et [docs/COMMANDES.md](../../docs/COMMANDES.md) en sortent. `commands_tests.blood` échoue si `studio/forge` connaît une commande que la liste n'a pas, ou l'inverse, et lance chaque exemple dans un dossier à lui. Ce qu'il ne fait pas :

- une dizaine de lignes sont celles que `register_tests.blood` lance déjà (`make`, `ways`, `vitrine`…) : une fois suffit ;
- `push`, `pull`, `versions`, `rollback` et `stats` sont lancés sans clé ni réseau, et doivent s'arrêter avec une phrase ;
- `desk` est lancé avec `--image` ; `ways` et `plan usine` avec une petite fiche ; les deux films durent une seconde et demie ;
- `compat` prend des minutes et `watch` ne finit pas : ils sont seulement vus commencer.

Mesuré sur `demandes/cent.txt`, écrit et envoyé avant le premier mot de la liste : la bonne commande est première 89 fois sur 100 au premier essai, 97 après avoir corrigé les mots, et toujours parmi les trois. Dix autres pour `studio kit` et `studio reprise`, écrites avant leurs mots (`nouvelles.txt`) : 10. Trente pour la vague suivante (`suite.txt`), écrites avant leurs mots mais envoyées avec eux : 29 premières, 30 parmi les trois. Sur `demandes/controle.txt`, quarante autres, regardées une fois les mots finis et jamais réglées : 38 et 40. Les deux listes et les mots ont le même auteur : de vraies demandes donneront moins. Ajouter une liste neuve vaut mieux que régler celles-ci.

Un mot que rien ne connaît (« licorne ») propose de le chercher dans le catalogue et dans le jeu.

## Brancher

Construire une fois : `make game-tools`. Puis, depuis le dossier qui contient les jeux, ou avec `--root` :

```sh
build/studio mcp --installe games/MonJeu           # montre ce qui serait écrit
build/studio mcp --installe games/MonJeu --write   # l'écrit : .mcp.json (Claude Code) et opencode.json (OpenCode)
```

Les fichiers vont dans le dossier du jeu, là où ces clients regardent ; un dossier qui contient des jeux marche aussi. Ils ont des chemins de la machine : `.gitignore` les tient hors de Git, et un fichier que Git suit déjà est refusé. Les autres serveurs, et les options déjà choisies (`--read-only`, `--groups`), restent. Relancer ne change rien. `--client claude` ou `--client opencode` : un seul des deux. Claude Code demande une fois d'accepter le serveur.

À la main, ou pour un autre client :

**Claude Code**

```sh
claude mcp add bloodstudio -- /chemin/BloodStudio/build/studio mcp --root /chemin/BloodStudio
```

Ou, pour tout un projet, un fichier `.mcp.json` : `build/studio mcp --root . --config claude > .mcp.json`.

**OpenCode** : `build/studio mcp --root . --config opencode` donne le texte à mettre dans `opencode.json`.

`--config` n'écrit rien et donne les chemins entiers de cette machine : ne pas versionner son résultat. Tout autre client : lancer `build/studio mcp --root DOSSIER`, une session par client.

| Option | Effet |
| --- | --- |
| `--root DOSSIER` | les jeux sont dedans ; sans elle, le dossier courant |
| `--only games/MonJeu` | un seul jeu : les outils ne demandent plus `project` et ne peuvent pas en nommer un autre |
| `--groups juger,images` | les outils de ces groupes, et `base` ; sans elle, `base` seul ; `--groups tout` : tous |
| `--read-only` | rien qui change un jeu ou son `build/` |
| `--help` | la liste des capacités |

## Le chemin d'un jeu

1. `game_sheet` montre une fiche, avec `genre` les mots de ce genre seuls. `game` en fait le jeu, construit et joué.
2. `play`, `note`, `next` disent ce qui va et quoi faire ensuite.
3. `board` montre une partie en douze moments, `see` une image, `vitrine` l'icône et les miniatures, `light` une ambiance de lumière.
4. `notes` dit pourquoi le jeu est ainsi, `context` où regarder, `read` lit, `edit` change, `play` vérifie. `fix` corrige ce qui est sûr. `write_note` garde le pourquoi d'un choix : règle, décision, essai ou style, lié à un script, un réglage ou un objet.
5. `replay` revoit une partie : un instant, l'histoire d'un joueur ou d'un objet, ce qu'une valeur changée fait.
6. Un autre jeu : `variant` garde la progression, `ways` en fait trois d'une fiche, `take` et `variant_take` prennent une seule pièce. `theme`, `world` et `balance` changent le style, le relief et les prix ; `niveau` fait un jeu de plateforme vu de côté.
7. `idea`, avant tout, donne la fiche d'une idée et ses promesses ; `demande` dit si le jeu les tient, avec la partie et la seconde ; `plan_check` commence par le premier geste qui manque. `build` ou `make` donnent la place. `push` montre ce qui partirait : le propriétaire le fait lui-même.

## Les groupes : ne charger que son travail

La liste des outils est lue par l'IA à chaque session. Sans rien, elle est courte : `base` seul, qui est toujours là. L'outil `groups` montre les autres groupes ; avec `open` (`"monde"`, `"sons images"`, le nom d'un outil comme `"vitrine"`, un mot comme `"objets"`, ou `"tout"`), il les ajoute à la session et le client reçoit `notifications/tools/list_changed`. Un client qui ne relit pas sa liste prend `--groups` au départ. Ouvrir un groupe n'ouvre pas ce que `--only` ou `--read-only` ferment. Sans session (2026), l'ouverture vaut pour tout le serveur, et le client relit la liste après ses 60 secondes.

Le groupe `projet` (`new`, `copy`, `remove`, `check`, `build`, `make`, `notes`, `write_note`) n'est pas dans la liste du départ, mais ses outils répondent sans être ouverts : ils étaient dans `base`, et un client qui les connaît ne voit pas de différence.

Octets de la réponse à `tools/list`, tous les programmes construits (`blood` absent du PATH : trois outils de moins) :

| Session | Outils | Octets |
| --- | --- | --- |
| sans rien, avant cette mesure | 24 | 12695 |
| sans rien : `base` seul | 17 | 7477 |
| `--groups tout` | 174 | 92 Ko |
| `--groups projet` | 32 | 14 Ko |
| `--groups juger` | 38 | 19 Ko |
| `--groups monde` | 39 | 20 Ko |
| `--groups morceaux` | 25 | 11 Ko |
| `--groups variantes` | 24 | 11 Ko |
| `--groups ecrans` | 30 | 14 Ko |
| `--groups images` | 35 | 17 Ko |
| `--groups formes` | 31 | 16 Ko |
| `--groups sons` | 28 | 14 Ko |
| `--groups atelier` | 30 | 16 Ko |
| `--groups roblox` | 27 | 11 Ko |
| `--groups ensemble` | 22 | 10 Ko |

**`use` lance un outil par son nom**, groupe ouvert ou non : `{"tool_name":"undo","with":{"by":"Léo"}}`. Mesuré le 2 janvier 2027 : Claude Code, lancé par `claude -p`, ne relit pas sa liste après `tools/list_changed`, et une IA sans terminal restait avec les seize outils du départ. `use` ne donne aucun droit de plus : `--only`, `--read-only`, les arguments et l'accord du propriétaire sont vérifiés comme pour l'outil nommé. `groups` avec `open` donne chaque outil avec ses arguments, `undo(by revision key)`, `!` après ceux qu'il faut.

Un outil d'un groupe fermé répond en disant comment l'ouvrir. `capabilities` donne tous les groupes, et avec `group` ce que fait chacun de ses outils, chargé ou non.

## Ce que l'IA lit pour faire un jeu

Le même échange, du premier appel au jeu noté puis corrigé, en caractères lus par l'IA (images à part, chaque réponse comptée une fois) :

| Appel | Avant | Maintenant |
| --- | --- | --- |
| ouverture et liste | 13 129 | 7 961 |
| `game_sheet`, maintenant avec `genre` | 4 220 | 2 574 |
| `game`, deux fois | 1 051 | 519 |
| `play`, deux fois | 6 638 | 702 |
| `note`, deux fois | 6 793 | 3 761 |
| `next` | 560 | 503 |
| `fix` | 2 540 | 679 |
| `read`, `edit`, `board` | 1 063 | 1 013 |
| **en tout** | **35 994** | **17 712** |

Avec le protocole de 2026 : 17 944. Depuis, la fiche d'exemple a grandi avec les kits : 19 268 et 19 500. L'échange est dans [`echange.txt`](echange.txt) ; `road_tests.blood` le refait avec les deux protocoles et refuse plus de 19 500 : la marge est pour les mots de la note, qui ne sont pas écrits ici.

- Une partie réussie dit son nom, sa durée et combien elle a vérifié ; une partie ratée dit tout. `detail: true` rend la réponse entière de `play`, `game`, `note`, `fix`, `balance`, `kits`, `screens` et `vitrine`.
- Sur le fil, une réponse est encore écrite deux fois : `content` et `structuredContent`. Ce que le modèle en lit dépend du client.

## Où en est un outil long

Avec un `progressToken`, une nouvelle par seconde dit qui travaille et ce qui est fini : `note : 4 s ; en cours : la note, un faux joueur essaie tout ; fini : les écrans sur six appareils`. Pour une vidéo, les secondes de film déjà reçues. Au deuxième appel du même outil sur le même jeu, le temps du premier est dit, et donné dans `total`. Cela se lit dans `/proc` : sur un autre système que Linux, il ne reste que les secondes. Dans `robot`, un seul programme fait tout : son étape à lui n'est pas dite.

## Refaire un appel après une coupure

`tools/list` donne `idempotentHint` : vrai quand le même appel peut repartir si sa réponse s'est perdue. Le deuxième ne fait rien de plus, ou il est refusé. C'est le cas de ce qui lit, de ce qui n'écrit que dans `build/`, et de `edit`, `create`, `remove`, `copy`, `new`, `game`, `map`, `theme`, `world`, `lang`, `variant` : les tests les lancent deux fois et comparent les sources. `readOnlyHint` est éprouvé aussi : chaque exemple qui lit ne change aucun fichier, `build/` compris, sauf une réponse longue dans `build/mcp/` ; ce qui fabrique `build/` ne change aucune source ; ceux qui durent moins de cinq minutes au plus, et `note`, sont appelés deux fois et répondent la même chose. `change`, `undo` et `redo` ne se refont qu'avec la même `key`, ce que `capabilities` dit dans `again`.

## Voir les images

Une réponse porte l'image elle-même (contenu `image` du protocole), à côté du texte :

- `see` : une image du jeu, PNG, JPEG ou WebP, réduite à `width` points, 768 sans rien, 1600 au plus.
- `board` : une partie en une planche de douze moments, du début à la fin, chacun avec son heure en secondes au-dessus. Sans serveur : `build/studio mcp planche JEU PARTIE`. RoyaumeMine, 33 s de jeu : 6,6 s sur 4 cœurs, 1280 points de large, 176 Ko.
- `replay` avec `at`, `texture`, `pixel`, `vfx`, `anim`, `film` avec `still`, `model`, `sculta_draw`, `ui_preview`, `render_photo`, et les autres qui dessinent : la planche à regarder vient avec la réponse.

- `armes`, `perso`, `light`, `vitrine`, `vfx` : ce qui se juge à l'œil avant d'entrer dans un jeu.

`image` dit son chemin, sa taille et ses octets ; `full`, ceux du fichier quand l'image montrée est plus petite. Un outil qui échoue laisse l'ancienne image : elle attend à côté (`NOM.avant`) et revient. L'image part en PNG, ou en JPEG quand il pèse moins de la moitié. Quand elle est déjà assez petite, le fichier part tel quel.

## Ce qui n'est pas un outil

Un nom inconnu donne les plus proches. Un nom d'avant donne le nouveau. Et une commande du studio qui reste dehors répond avec la ligne exacte à lancer et pourquoi :

| Commande | Pourquoi |
| --- | --- |
| `build/studio terrain ile ILE.rbxl` | il écrit une place Roblox, pas un jeu ; le relief d'un jeu se fait par world |
| `build/studio versions games/NOM` | il parle au réseau avec la clé du propriétaire |
| `build/studio enligne games/NOM` | il parle au réseau avec la clé du propriétaire |
| `build/studio stats games/NOM` | il parle au réseau avec la clé du propriétaire |
| `build/studio assets games/NOM` | il parle au réseau avec la clé du propriétaire |
| `build/studio sync games/NOM` | il reçoit de Git par le réseau |
| `build/studio share games/NOM` | il publie sur Git |
| `build/studio plan IDEE.txt DOSSIER` | il écrit des tâches pour plusieurs agents, dans un dossier qui n'est pas un jeu, et « plan usine » prend toute la machine |
| `build/studio compat .` | il lance les épreuves du studio sur des fichiers Roblox ; rien à lire pour un jeu |
| `build/studio swarm .` | il sert à faire le studio, pas un jeu |
| `build/studio pack --help` | il sert à faire le studio, pas un jeu |
| `build/studio proof --all` | il sert à faire le studio, pas un jeu |
| `build/studio cost games/NOM --session FICHIER` | il lit le journal d'une session, hors des jeux |
| `build/studio desk games/NOM` | il ouvre une fenêtre |
| `build/studio lien games/NOM` | il reste ouvert tant qu'on travaille |
| `build/bloodstudio-audio ai --prompt TEXTE --out FICHIER` | il appelle un service payant avec une clé |
| `python3 tools/mesh_pipeline.py blender --in FICHIER --out FICHIER` | il demande Blender, un programme d'ailleurs |
| `python3 tools/mesh_pipeline.py blender-status` | il demande Blender, un programme d'ailleurs |
| `build/studio kit neuf` | il fabrique un kit dans le dépôt, hors d'un jeu, ou en reçoit un par le réseau ; ceux qui sont prêts se prennent par add |
| `build/studio veille games/NOM --une-fois` | il reste ouvert et attend les enregistrements ; check après chaque changement dit la même chose |
| `build/studio retour games/NOM PLACE` | sa place vient de Roblox Studio, hors des jeux |
| `build/studio rig lire FICHIER` | son fichier de mouvement ou de corps vient d'un autre logiciel, hors des jeux : au propriétaire de le donner |
| `build/studio media dit FICHIER` | son fichier vient d'ailleurs, hors des jeux ; contents liste ceux du jeu |
| `build/studio compte games/NOM` | la clé ne passe que par le terminal du propriétaire ; ici, roblox_account dit l'état et roblox_games la liste |
| `build/studio envoi games/NOM` | il parle au réseau avec la clé du propriétaire |

## Le registre

`registry.blood` a une ligne par capacité : nom, version, droit, temps au plus, entrées, sorties, mots donnés au studio, programmes demandés, effets, annulation, exemple et test. L'aide, `tools/list`, la vérification des arguments et la commande lancée en sortent. Ajouter une capacité, c'est ajouter une ligne :

```blood
Cap { name: "play", …, input: "project!", words: "play {project}", needs: "studio bloodstudio-luau", … }
```

- `input` : des noms de `PARAMS`, avec `!` quand il le faut.
- `input` prend aussi les seules valeurs permises : `format!=wav|ogg|mp3`.
- `shows` : l'image à montrer quand la réponse ne la nomme pas. `{x:|DOSSIER}` est un chemin du jeu, ou ce dossier du studio.
- `group` et `picture` : son groupe, et `true` si sa réponse porte l'image qu'elle nomme.
- `words` : un premier mot `=bloodstudio-audio` lance ce programme au lieu de `studio`. `{x:/--y}` est un chemin dans le jeu, `{x:=z}` vaut z sans rien, `{x:?a=--b,c=--d}` choisit ; `<{x:/}` donne un fichier à lire au programme, `>{x:/}` range sa réponse dans un fichier.
- `words` : `{x}` est l'argument x. `{x:--y}` donne `--y` et sa valeur s'il est là, `{x:!--y}` donne `--y` s'il n'est pas là. Vide : le serveur le fait lui-même.
- `needs` : `?` après un programme qui peut n'être encore qu'une place réservée, `~` devant un programme cherché dans le PATH.
- L'exemple est lancé par les tests. Une ligne fausse ne passe pas. Un exemple long a sa partie dans `PARTS` (`register_tests.blood`), pour tenir dans les 30 s d'un test.
- Un argument `Folder` est toujours gardé sous la racine, sans lien, et refusé avec `--only`.

| Droit | Ce qu'il touche | Annulé pendant le travail |
| --- | --- | --- |
| lire | rien, sauf une réponse longue rangée dans `build/mcp/` | arrêté |
| construire | `build/` seulement ; `out` et `preview` y sont toujours | arrêté |
| changer | les sources du jeu | finit, pour ne pas laisser un jeu à moitié écrit ; la réponse n'est pas envoyée |
| accord | rien : sortirait de la machine | arrêté |

`capabilities` donne l'état de chacune : `ready`, `unavailable` avec `why` et `check` (la commande pour le voir), `read_only`, `one_game` (fermée par `--only`), `not_loaded` (fermée par `--groups`), `command_line`, `renamed` ou `approval_required`. Avec `name`, toute sa ligne. `tools/list` ne montre que ce qui marche maintenant.

## Ce qui est garanti

- **Un jeu est enfermé.** `..`, un chemin entier, un fichier caché, un lien symbolique n'importe où dans le jeu et un lien dur lu par `read` sont refusés. Un mot ne peut pas devenir une option.
- **Le code d'un jeu n'a aucun droit.** Un test de `tests/` qui demande un fichier ou une fonction C est refusé par le compilateur.
- **Rien ne sort.** `push`, `pull` et `rollback` rendent un aperçu, `"status":"approval_required"` et la commande. Aucun argument ne donne l'accord. Une exception, sans clé : `roblox_games` demande à Roblox les expériences publiques du compte nommé, et seul ce nom part.
- **La clé de Roblox reste fermée.** Les programmes lancés ne reçoivent pas `ROBLOX_API_KEY`, ni aucune autre variable que le chemin, le dossier personnel, la langue, le dossier temporaire et l'adresse du faux Roblox des essais. Ils reçoivent `STUDIO_SANS_CLE=1`, qui leur ferme aussi la clé gardée sur cet ordinateur ([`studio/compte`](../compte/README.md)) : `roblox_account` dit qu'elle est là, aucun outil ne la lit, ne l'écrit, ne l'essaie ni ne l'efface.
- **Un changement se défait.** `edit`, `create` et `remove` demandent la révision lue, refusent un conflit sans rien écraser (`edit` garde ce que d’autres ont écrit ailleurs dans le fichier, et le dit : `merged`), et rendent dans `undo` l'appel qui revient en arrière. `change` a `undo` et `redo`.
- **Une session est prévenue.** Quand un fichier qu'elle a lu avec `read` a été changé par un autre, la réponse suivante le dit une fois : `changed_since_read`. Les outils du groupe `ensemble` disent qui est là (`people`), réservent (`hold`, `release`), donnent les nouvelles (`news`) et coupent un travail en parts (`parts`). Faire des copies et les réunir reste à la ligne de commande : `build/studio ensemble copy` et `join`.
- **Une réponse est courte.** Un objet JSON sur une ligne, qui dit toujours `ok`. Au-delà de 8 Kio, elle est rangée dans `build/mcp/` : la réponse en donne le début, et dans `next` l'appel de `read` qui ouvre la suite. Une session en lecture seule reçoit jusqu'à 16 Kio, puis le début et comment demander moins.
- **La sortie standard n'a que le protocole.** Le reste va sur la sortie d'erreur.
- **Un outil à la fois**, dans l'ordre demandé. Pendant ce temps, `ping`, la liste et l'annulation répondent tout de suite. Avec un `progressToken`, une nouvelle par seconde. Un outil qui récrit tout un jeu (`game`, `theme`, `world`…) le tient, et les autres attendent leur tour, vingt secondes au plus. Un changement d’un endroit (`change`, `undo`, `redo`, `edit`) n’attend que ceux-là : ni une partie, ni un `build`, ni un autre changement ne le refuse.
- **Un arrêt** du serveur (SIGTERM, SIGINT, SIGHUP) arrête aussi ses programmes. Quand l'entrée se ferme, ce qui était demandé finit d'abord.

## L'ancien serveur Node, outil par outil

Les 40 outils de `agents/`, demandés aux deux serveurs par `parity_tests.blood` : même travail, puis comparaison du fichier écrit, octet pour octet, ou de chaque texte et nombre de la réponse. Un outil que Node aurait en plus ferait échouer le test.

| Node | Ici | État | Détail |
| --- | --- | --- | --- |
| `list_workspaces` | `games` | prouvé | Donne tous les jeux du dossier, copies comprises ; `client: une session gardée…` pour un seul |
| `fork_project` | `copy` | prouvé | Le dossier de la copie se choisit ; `client: une copie est un autre jeu` |
| `list_scripts` | `files` | prouvé | Tous les fichiers, et non les seuls scripts ; `node_tests.blood` |
| `read_script` | `read` | prouvé | Même texte, et sa révision |
| `edit_script` | `edit` | prouvé | Même fichier, octet pour octet ; la révision est demandée |
| `build_place` | `build` | partiel | Un jeu du studio (`studio.game`) : oui, `client: fiche, jeu, partie…`. Un projet Rojo (`*.project.json` seul) passe d'abord par `import`, qui lit ses sources sans Rojo |
| `playtest_place` | `play` | partiel | Une partie de `play/` est jouée et vérifiée ; un projet Rojo se joue après `import`. Node lance Lune et un contrôle écrit pour JumpLab |
| `transpile_blood` | `transpile_blood` | prouvé | Mêmes valeurs dans la réponse |
| `render_photo` | `render_photo` | prouvé | Même PNG, octet pour octet, et l'image est toujours montrée |
| `ui_devices` | `ui_devices` | prouvé | Mêmes valeurs dans la réponse |
| `ui_check` | `ui_check` | prouvé | Mêmes valeurs dans la réponse |
| `ui_preview` | `ui_export` | prouvé | Même SVG avec `ui_export` et `format: "svg"` ; `ui_preview` d'ici montre un PNG |
| `ui_export` | `ui_export` | prouvé | Même fichier, octet pour octet |
| `sculta_eval` | `sculta_eval` | prouvé | Mêmes mesures ; l'image est un autre outil, `sculta_draw` |
| `sculta_import` | `sculta_import` | prouvé | Mêmes valeurs dans la réponse |
| `sculta_check` | `sculta_check` | prouvé | Mêmes valeurs dans la réponse |
| `sculta_rig` | `sculta_rig` | prouvé | Même fichier, octet pour octet |
| `sculta_weights` | `sculta_weights` | prouvé | Mêmes valeurs dans la réponse |
| `sculta_animate` | `sculta_animate` | prouvé | Même fichier, octet pour octet |
| `blender_status` | — | pas ici | Demande Blender |
| `blender_mesh` | — | pas ici | Demande Blender. Pour alléger une forme écrite en Sculta : `model` en fait trois niveaux |
| `audio_presets` | `audio_presets` | prouvé | Mêmes valeurs dans la réponse |
| `audio_loudness` | `audio_loudness` | prouvé | Mêmes valeurs dans la réponse |
| `audio_sfx` | `audio_sfx` | prouvé | Même fichier, octet pour octet |
| `audio_music` | `audio_music` | prouvé | Même fichier, octet pour octet |
| `audio_edit` | `audio_edit` | prouvé | Même fichier, octet pour octet |
| `audio_layer` | `audio_layer` | prouvé | Même fichier, octet pour octet |
| `audio_export` | `audio_export` | prouvé | Même fichier, octet pour octet |
| `audio_ai` | — | pas ici | Service payant avec une clé : `build/bloodstudio-audio ai` |
| `craft_export` | `craft_export` | prouvé | Même fichier, octet pour octet |
| `thumbs_brief` | `thumbs_brief` | prouvé | Mêmes valeurs dans la réponse |
| `thumbs_generate` | `thumbs_generate` | prouvé | La demande seulement (`--dry-run`) ; l'envoi payant reste `build/bloodstudio-art thumbs generate --live` |
| `thumbs_compare` | `thumbs_compare` | prouvé | Mêmes valeurs dans la réponse |
| `thumbs_critique` | `thumbs_critique` | prouvé | Mêmes valeurs dans la réponse |
| `vfx_gen` | `vfx_gen` | prouvé | Même fichier, octet pour octet |
| `vfx_check` | `vfx_check` | prouvé | Mêmes valeurs dans la réponse |
| `vfx_presets` | `vfx_presets` | prouvé | Mêmes valeurs dans la réponse |
| `vfx_chain` | `vfx_chain` | prouvé | Même fichier, octet pour octet |
| `interior_gen` | `interior_gen` | prouvé | Même fichier, octet pour octet |
| `interior_check` | `interior_check` | prouvé | Mêmes valeurs dans la réponse |

**Avant de retirer Node** : les projets Rojo seuls (`examples/JumpLab`) passent par `studio import`, sans Rojo. Le reste de `agents/` n'est pas un outil MCP et n'est pas comparé ici : la page web (`ui.mjs`), la commande `compare`, et le choix `--workspace`, qui est `--only` ici.

Les arguments changent un peu : `project` partout, `path` au lieu de `in`, `document`, `sheet` et `plan`, `text` au lieu de `source`, `out` au lieu de `output`, toujours dans `build/`. Demander un ancien nom répond avec le nouveau.

## Limites

- Un serveur tué par SIGKILL ne peut pas arrêter le programme en cours : il finit seul.
- Un lien posé par un autre programme entre la vérification et le travail n'est pas vu.
- Une annulation de `make` laisse un `build/` incomplet : le relancer.
- Un projet Rojo seul (`*.project.json`, sans `studio.game`) : `import` d'abord, puis `build` et `play`. Ses sources ne sont pas récrites.
- `board` montre ce que dessine `replay` : les images d'un écran y sont grises, et l'écran est celui du premier joueur.
- `light` montre un décor témoin, pas la carte du jeu. `vitrine` rend `ok: false` quand les parties ne montrent pas quatre choses : les images faites sont là, et `manque` dit quoi jouer.
- `ui_preview` montre le fichier seul : un texte mis par un script n'y est pas. Pour juger un écran en jeu : `board`, `replay` avec `at`, ou `ux`.
- Une forme de `models/` ou un `.obj` peut nommer un autre fichier de forme (`import("…")`) : c'est `sculta-blood` qui l'ouvre, même hors du jeu, dans `model` comme dans `build`.
- `variant_take`, `take`, et le premier `theme` ou `world` d'un jeu ne se défont pas d'un coup : faire `copy` avant.

## Les deux protocoles

Le même programme sert les deux, demande par demande.

- **Avec session** (2025-11-25, 2025-06-18) : `initialize`, puis `notifications/initialized`.
- **Sans session** (2026-07-28) : chaque demande porte sa version et les capacités du client dans `_meta`. Une demande est lue ainsi si `_meta` a un de ces champs, si c'est `server/discover`, ou si rien n'a encore ouvert de session.

Chaque règle de 2026-07-28 qui touche un serveur d'outils sur l'entrée standard, et son test (`era_tests.blood` ; le nom est coupé) :

| Règle | Ici | Test |
| --- | --- | --- |
| `server/discover` existe : versions, capacités, guide, `ttlMs`, `cacheScope` | fait ; `supportedVersions` ne donne que 2026-07-28, la seule qui va dans `_meta` | `2026: server/discover answers…` |
| chaque résultat a `resultType` ; `_meta` dit le nom du serveur | `complete`, et `bloodstudio` | le même, et `client: un client de 2026…` |
| version inconnue : -32022, avec `supported` et `requested` | fait | `2026: a version that is not served…` |
| version ou capacités absentes de `_meta` : -32602, avec l'`id` | fait ; `clientInfo` peut manquer | `2026: a request whose _meta…` |
| rien n'est retenu d'une demande à la suivante | fait ; une session peut s'ouvrir après | `2026: nothing is kept…` |
| -32002 et les numéros réservés ne sortent pas | seul -32022 | `2026: no number…` |
| `ping`, `initialize` et ce qui n'est pas annoncé : -32601 | fait, `subscriptions/listen` compris | `2026: methods that are gone…` |
| outil inconnu ou demande mal faite : -32602 ; mauvais argument : résultat avec `isError` | fait | `2026: a wrong argument…` |
| la liste : même ordre, `ttlMs`, `cacheScope`, -32602 pour un `cursor` inconnu | 60 s, `private` : la liste change quand un programme est construit | `client: un client de 2026…`, `2026: a wrong argument…` |
| progression avec le jeton reçu ; rien après une annulation | fait | `2026: progress…`, `client: un client de 2026…`, `client: progression, annulation…` |
| pas de réponse à une notification, même mal faite | fait | `2026: progress…` |
| un message par ligne, rien d'autre sur la sortie | fait | chaque test `client:` relit chaque ligne |
| finir quand l'entrée se ferme | fait, après ce qui est demandé | `client: la fin de l'entrée…` |

Ne nous touchent pas : HTTP, ressources, modèles de texte, journal, questions au client (-32021), abonnements. Une ligne dont l'`id` ne se lit pas reçoit `"id":null`, comme JSON-RPC le veut ; le schéma de 2026 voudrait qu'il soit absent.

**Un client d'aujourd'hui reçoit les mêmes octets**, à part la liste, le guide, et `listChanged`, vrai depuis que `groups` ouvre des outils. Une seule autre réponse change : une demande autre que `ping` envoyée avant `initialize` était refusée par -32002, elle l'est par -32602. Entre `initialize` et `notifications/initialized`, rien ne change.

## Pourquoi pas `pkg/mcp`

Le paquet `mcp` de Blood 0.0.29 est en Blood pur, et il connaît les deux protocoles (`mcp.Version.era`). Il n'est pas pris, pour une raison : un paquet `mcp` du dépôt ne peut pas porter le même nom que celui du dehors, et le nom est déjà réservé par `studio/workspace.blood` et `tools/build-tools.sh`. Le plus petit programme qui le montre : deux paquets, `mcp` et `srv`, puis dans `srv` :

```text
$ blood pkg add mcp.stdio --caps Stdio
pkg: external dependency 'mcp' (introduced via mcp.stdio -> mcp) cannot shadow local workspace member 'mcp'
```

Le protocole utile ici tient dans `protocol.blood`. Pour passer au paquet : renommer ce dossier en `studio_mcp`, l'ajouter à `studio/package.lock`, et garder le registre et `work.blood`.

## Preuves

`cd studio && blood test mcp`, après `make game-tools` : un client en Blood (`client_tests.blood`) mène les vrais programmes, sans Node dans leur PATH. Une fiche devient un jeu, il est joué, noté, changé, cassé, réparé, corrigé et construit deux fois à l'identique. Puis l'enfermement, les conflits, l'annulation, l'arrêt et chaque exemple du registre, en seize parts qui tournent en même temps. Pour chaque outil qui dessine, l'image reçue est ouverte, mesurée, et ne doit pas être d'une seule couleur. Ce que le registre dit de l'annulation de `theme`, `world` et `variant` est refait, fichier par fichier.

`node_tests.blood` pose 27 demandes à ce serveur et à celui de Node : ouverture, découverte, erreurs, droits, lecture et changement ont le même sens, et le fichier changé a les mêmes octets. Sans Node sur la machine, le test garde ce côté-ci et écrit que le témoin n'a pas été interrogé.

Différences voulues : Node refuse la liste avant l'ouverture par -32002, celui-ci par -32602 ; Node retient ce qui a été lu, celui-ci demande la révision ; Node liste les scripts, celui-ci tous les fichiers.

Mesuré le 1er janvier 2027 sur une machine cloud, sur le même petit projet : ouverture 1,2 ms contre 30 ms, une lecture 0,06 ms contre 0,19 ms, mémoire 2,7 Mo contre 45 Mo. La liste faisait alors 28 Ko pour 52 outils, contre 2,8 Ko pour 6 ; voir plus haut pour celle d'aujourd'hui.

Témoins hors du dépôt, le même jour : une même session, 30 réponses, a les mêmes octets avant et après l'ajout de 2026, pour trois versions demandées (la liste a grandi ensuite) ; 16 messages de 2026 sont justes d'après le schéma officiel `schema/2026-07-28/schema.json`. La suite `@modelcontextprotocol/conformance` 0.2.0 n'a pas été lancée : elle ne parle que HTTP et demande un pont.
