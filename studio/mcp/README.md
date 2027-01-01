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
4. `build` ou `make` donnent la place. `push` montre ce qui partirait : le propriétaire le fait lui-même.

## Le registre

`registry.blood` a une ligne par capacité : nom, version, droit, temps au plus, entrées, sorties, mots donnés au studio, programmes demandés, effets, annulation, exemple et test. L'aide, `tools/list`, la vérification des arguments et la commande lancée en sortent. Ajouter une capacité, c'est ajouter une ligne :

```blood
Cap { name: "play", …, input: "project!", words: "play {project}", needs: "studio bloodstudio-luau", … }
```

- `input` : des noms de `PARAMS`, avec `!` quand il le faut.
- `words` : `{x}` est l'argument x. `{x:--y}` donne `--y` et sa valeur s'il est là. Vide : le serveur le fait lui-même.
- `needs` : `?` après un programme qui peut n'être encore qu'une place réservée, `~` devant un programme cherché dans le PATH.
- L'exemple est lancé par les tests. Une ligne fausse ne passe pas.

| Droit | Ce qu'il touche | Annulé pendant le travail |
| --- | --- | --- |
| lire | rien, sauf une réponse longue rangée dans `build/mcp/` | arrêté |
| construire | `build/` seulement | arrêté |
| changer | les sources du jeu | finit, pour ne pas laisser un jeu à moitié écrit ; la réponse n'est pas envoyée |
| accord | rien : sortirait de la machine | arrêté |

`capabilities` donne l'état de chacune : `ready`, `unavailable` avec `why` et `check` (la commande pour le voir), `read_only` ou `approval_required`. Avec `name`, toute sa ligne. `tools/list` ne montre que ce qui marche maintenant.

## Ce qui est garanti

- **Un jeu est enfermé.** `..`, un chemin entier, un fichier caché, un lien symbolique n'importe où dans le jeu et un lien dur lu par `read` sont refusés. Un mot ne peut pas devenir une option.
- **Le code d'un jeu n'a aucun droit.** Un test de `tests/` qui demande un fichier ou une fonction C est refusé par le compilateur.
- **Rien ne sort.** `push`, `pull` et `rollback` rendent un aperçu, `"status":"approval_required"` et la commande. Aucun argument ne donne l'accord. Les programmes lancés ne reçoivent pas `ROBLOX_API_KEY`, ni aucune autre variable que le chemin, le dossier personnel, la langue et le dossier temporaire.
- **Un changement se défait.** `edit`, `create` et `remove` demandent la révision lue, refusent un conflit sans rien écraser, et rendent dans `undo` l'appel qui revient en arrière. `change` a `undo` et `redo`.
- **Une réponse est courte.** Un objet JSON sur une ligne, qui dit toujours `ok`. Au-delà de 16 Kio, elle est rangée dans `build/mcp/` et `read` en donne les pages.
- **La sortie standard n'a que le protocole.** Le reste va sur la sortie d'erreur.
- **Un outil à la fois**, dans l'ordre demandé. Pendant ce temps, `ping`, la liste et l'annulation répondent tout de suite. Avec un `progressToken`, une nouvelle par seconde. Deux sessions ne changent pas le même jeu en même temps.
- **Un arrêt** du serveur (SIGTERM, SIGINT, SIGHUP) arrête aussi ses programmes. Quand l'entrée se ferme, ce qui était demandé finit d'abord.

## Limites

- Un serveur tué par SIGKILL ne peut pas arrêter le programme en cours : il finit seul.
- Un lien posé par un autre programme entre la vérification et le travail n'est pas vu.
- Une annulation de `make` laisse un `build/` incomplet : le relancer.
- Les outils d'images, de sons, de modèles 3D et de traduction du serveur Node (`render_photo`, `audio_*`, `sculta_*`, `ui_*`, `vfx_*`, `interior_*`, `thumbs_*`, `craft_*`, `transpile_blood`) ne sont pas encore ici. Le serveur Node reste donc en place.
- `share`, `sync`, `versions`, `assets` et `stats` parlent au réseau : ils restent sur la ligne de commande.

## Pourquoi pas `pkg/mcp`

Le paquet `mcp` de Blood 0.0.29 est en Blood pur, sans dépendance hors de `jsonrpc`, et il est bon. Il n'est pas pris, pour une raison : un paquet `mcp` du dépôt ne peut pas porter le même nom que celui du dehors, et le nom est déjà réservé par `studio/workspace.blood` et `tools/build-tools.sh`. Le plus petit programme qui le montre : deux paquets, `mcp` et `srv`, puis dans `srv` :

```text
$ blood pkg add mcp.stdio
pkg: external dependency 'mcp' (introduced via mcp.stdio -> mcp) cannot shadow local workspace member 'mcp'
```

Le protocole utile ici tient dans `protocol.blood`. Pour passer au paquet : renommer ce dossier en `studio_mcp`, l'ajouter à `studio/package.lock`, et garder le registre et `work.blood`.

## Preuves

`cd studio && blood test mcp`, après `make game-tools` : un client en Blood (`client_tests.blood`) mène les vrais programmes, sans Node dans leur PATH. Une fiche devient un jeu, il est joué, noté, changé, cassé, réparé, corrigé et construit deux fois à l'identique. Puis l'enfermement, les conflits, l'annulation, l'arrêt et chaque exemple du registre.

`node_tests.blood` pose 27 demandes à ce serveur et à celui de Node : ouverture, découverte, erreurs, droits, lecture et changement ont le même sens, et le fichier changé a les mêmes octets. Sans Node sur la machine, le test garde ce côté-ci et écrit que le témoin n'a pas été interrogé.

Différences voulues : Node retient ce qui a été lu, celui-ci demande la révision ; Node liste les scripts, celui-ci tous les fichiers.

Mesuré le 1er janvier 2027 sur une machine cloud, sur le même petit projet : ouverture 1,2 ms contre 30 ms, une lecture 0,06 ms contre 0,19 ms, mémoire 2,7 Mo contre 45 Mo. La liste fait 14 Ko pour 31 outils, contre 2,8 Ko pour 6.
