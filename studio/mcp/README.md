# mcp : piloter le studio avec n'importe quelle IA

`build/studio mcp` est un serveur [MCP](https://modelcontextprotocol.io) sur l'entrée et la sortie standard, écrit en Blood. Il n'a besoin ni de Node, ni du réseau, ni d'un écran. Il lance les programmes du studio : mêmes mots et même réponse que la ligne de commande.

## Brancher

Construire une fois : `make game-tools`. Puis, depuis le dossier qui contient les jeux, ou avec `--root` :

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
| `--read-only` | rien qui change un jeu ou son `build/` |
| `--help` | la liste des capacités |

## Le chemin d'un jeu

1. `game_sheet` montre une fiche. `game` en fait le jeu, construit et joué.
2. `play`, `note`, `next` disent ce qui va et quoi faire ensuite.
3. `context` dit où regarder, `read` lit, `edit` change, `play` vérifie. `fix` corrige ce qui est sûr.
4. `replay` revoit une partie : un instant, l'histoire d'un joueur ou d'un objet, ce qu'une valeur changée fait.
5. Un autre jeu : `variant` garde la progression, `ways` en fait trois d'une fiche, `take` et `variant_take` prennent une seule pièce. `theme`, `world` et `balance` changent le style, le relief et les prix.
6. `build` ou `make` donnent la place. `push` montre ce qui partirait : le propriétaire le fait lui-même.

## Le registre

`registry.blood` a une ligne par capacité : nom, version, droit, temps au plus, entrées, sorties, mots donnés au studio, programmes demandés, effets, annulation, exemple et test. L'aide, `tools/list`, la vérification des arguments et la commande lancée en sortent. Ajouter une capacité, c'est ajouter une ligne :

```blood
Cap { name: "play", …, input: "project!", words: "play {project}", needs: "studio bloodstudio-luau", … }
```

- `input` : des noms de `PARAMS`, avec `!` quand il le faut.
- `words` : `{x}` est l'argument x. `{x:--y}` donne `--y` et sa valeur s'il est là, `{x:!--y}` donne `--y` s'il n'est pas là. Vide : le serveur le fait lui-même.
- `needs` : `?` après un programme qui peut n'être encore qu'une place réservée, `~` devant un programme cherché dans le PATH.
- L'exemple est lancé par les tests. Une ligne fausse ne passe pas. Un exemple long a sa partie dans `PARTS` (`register_tests.blood`), pour tenir dans les 30 s d'un test.
- Un argument `Folder` est toujours gardé sous la racine, sans lien, et refusé avec `--only`.

| Droit | Ce qu'il touche | Annulé pendant le travail |
| --- | --- | --- |
| lire | rien, sauf une réponse longue rangée dans `build/mcp/` | arrêté |
| construire | `build/` seulement | arrêté |
| changer | les sources du jeu | finit, pour ne pas laisser un jeu à moitié écrit ; la réponse n'est pas envoyée |
| accord | rien : sortirait de la machine | arrêté |

`capabilities` donne l'état de chacune : `ready`, `unavailable` avec `why` et `check` (la commande pour le voir), `read_only`, `one_game` (fermée par `--only`) ou `approval_required`. Avec `name`, toute sa ligne. `tools/list` ne montre que ce qui marche maintenant.

## Ce qui est garanti

- **Un jeu est enfermé.** `..`, un chemin entier, un fichier caché, un lien symbolique n'importe où dans le jeu et un lien dur lu par `read` sont refusés. Un mot ne peut pas devenir une option.
- **Le code d'un jeu n'a aucun droit.** Un test de `tests/` qui demande un fichier ou une fonction C est refusé par le compilateur.
- **Rien ne sort.** `push`, `pull` et `rollback` rendent un aperçu, `"status":"approval_required"` et la commande. Aucun argument ne donne l'accord. Les programmes lancés ne reçoivent pas `ROBLOX_API_KEY`, ni aucune autre variable que le chemin, le dossier personnel, la langue et le dossier temporaire.
- **Un changement se défait.** `edit`, `create` et `remove` demandent la révision lue, refusent un conflit sans rien écraser, et rendent dans `undo` l'appel qui revient en arrière. `change` a `undo` et `redo`.
- **Une réponse est courte.** Un objet JSON sur une ligne, qui dit toujours `ok`. Au-delà de 16 Kio, elle est rangée dans `build/mcp/` et `read` en donne les pages.
- **La sortie standard n'a que le protocole.** Le reste va sur la sortie d'erreur.
- **Un outil à la fois**, dans l'ordre demandé. Pendant ce temps, `ping`, la liste et l'annulation répondent tout de suite. Avec un `progressToken`, une nouvelle par seconde. Deux sessions ne changent pas le même jeu en même temps : chaque dossier nommé par un outil qui écrit est tenu, celui qui reçoit comme celui qui donne.
- **Un arrêt** du serveur (SIGTERM, SIGINT, SIGHUP) arrête aussi ses programmes. Quand l'entrée se ferme, ce qui était demandé finit d'abord.

## Limites

- Un serveur tué par SIGKILL ne peut pas arrêter le programme en cours : il finit seul.
- Un lien posé par un autre programme entre la vérification et le travail n'est pas vu.
- Une annulation de `make` laisse un `build/` incomplet : le relancer.
- Les outils d'images, de sons, de modèles 3D et de traduction du serveur Node (`render_photo`, `audio_*`, `sculta_*`, `ui_*`, `vfx_*`, `interior_*`, `thumbs_*`, `craft_*`, `transpile_blood`) ne sont pas encore ici. Le serveur Node reste donc en place.
- `share`, `sync`, `versions`, `assets` et `stats` parlent au réseau : ils restent sur la ligne de commande.
- Laissés aussi sur la ligne de commande : `plan` (il écrit des tâches pour plusieurs agents, dans un dossier qui n'est pas un jeu et que `read` n'ouvre pas ; `plan usine` prend toute la machine), `compat`, `pack`, `proof` et `swarm` (ils servent à faire le studio, pas un jeu), `map` (`theme` et `game` font déjà la carte), `lang`, `texture`, `pixel`, `vfx`, `anim`, `model` et `film` (pas encore étudiés ici). `api` n'est qu'une place réservée.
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

**Un client d'aujourd'hui reçoit les mêmes octets.** Une seule réponse change : une demande autre que `ping` envoyée avant `initialize` était refusée par -32002, elle l'est par -32602. Entre `initialize` et `notifications/initialized`, rien ne change.

## Pourquoi pas `pkg/mcp`

Le paquet `mcp` de Blood 0.0.29 est en Blood pur, et il connaît les deux protocoles (`mcp.Version.era`). Il n'est pas pris, pour une raison : un paquet `mcp` du dépôt ne peut pas porter le même nom que celui du dehors, et le nom est déjà réservé par `studio/workspace.blood` et `tools/build-tools.sh`. Le plus petit programme qui le montre : deux paquets, `mcp` et `srv`, puis dans `srv` :

```text
$ blood pkg add mcp.stdio --caps Stdio
pkg: external dependency 'mcp' (introduced via mcp.stdio -> mcp) cannot shadow local workspace member 'mcp'
```

Le protocole utile ici tient dans `protocol.blood`. Pour passer au paquet : renommer ce dossier en `studio_mcp`, l'ajouter à `studio/package.lock`, et garder le registre et `work.blood`.

## Preuves

`cd studio && blood test mcp`, après `make game-tools` : un client en Blood (`client_tests.blood`) mène les vrais programmes, sans Node dans leur PATH. Une fiche devient un jeu, il est joué, noté, changé, cassé, réparé, corrigé et construit deux fois à l'identique. Puis l'enfermement, les conflits, l'annulation, l'arrêt et chaque exemple du registre, en onze parts qui tournent en même temps. Ce que le registre dit de l'annulation de `theme`, `world` et `variant` est refait, fichier par fichier.

`node_tests.blood` pose 27 demandes à ce serveur et à celui de Node : ouverture, découverte, erreurs, droits, lecture et changement ont le même sens, et le fichier changé a les mêmes octets. Sans Node sur la machine, le test garde ce côté-ci et écrit que le témoin n'a pas été interrogé.

Différences voulues : Node refuse la liste avant l'ouverture par -32002, celui-ci par -32602 ; Node retient ce qui a été lu, celui-ci demande la révision ; Node liste les scripts, celui-ci tous les fichiers.

Mesuré le 1er janvier 2027 sur une machine cloud, sur le même petit projet : ouverture 1,2 ms contre 30 ms, une lecture 0,06 ms contre 0,19 ms, mémoire 2,7 Mo contre 45 Mo. La liste fait 28 Ko pour 52 outils, contre 2,8 Ko pour 6.

Témoins hors du dépôt, le même jour : une même session, 30 réponses, a les mêmes octets avant et après l'ajout de 2026, pour trois versions demandées (la liste a grandi ensuite) ; 16 messages de 2026 sont justes d'après le schéma officiel `schema/2026-07-28/schema.json`. La suite `@modelcontextprotocol/conformance` 0.2.0 n'a pas été lancée : elle ne parle que HTTP et demande un pont.
