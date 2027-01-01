# ops : lire un jeu et le changer sans risque

Une seule implémentation pour la ligne de commande, le serveur MCP et l'éditeur. Un jeu reste du texte : ces opérations changent les fichiers du jeu, rien d'autre, et jamais un jeu en ligne.

## Appeler

- Ligne de commande : `build/studio state|query|change|undo|redo DOSSIER …`
- Un autre programme (MCP, éditeur) lance `build/bloodstudio-ops` avec les mêmes mots. Ne pas mettre `ops` dans ses `deps` : Blood 0.0.29 refuse alors de construire `ops.main`, car un paquet qui a son propre programme ne peut pas être la dépendance d'un autre. `test_deps` est permis.
- Dans un test : `ops.run(["state", "games/Mine"])` rend `Answer { code, text }`, la même réponse.

## La boucle

```sh
build/studio query games/Mine --name Rocher --limit 2   # id et revision
build/studio change games/Mine move oufjr2qy2 3 0 0     # montre, n'écrit rien
build/studio change games/Mine --at rb927c7c4fa9c --write move oufjr2qy2 3 0 0
build/studio undo games/Mine
```

## Réponse

Une ligne de JSON, toujours avec : `schema` (1), `ok`, `op`, `source` (`local_files`), `project`, `revision`, `finding`, `evidence` (chemins dans le jeu), `next` (la commande utile suivante, ou vide). Un refus a aussi `error`, une phrase. Codes : 0 fait, 1 fichier inaccessible, 2 refusé.

`revision` résume le contenu de tous les fichiers du jeu : mêmes fichiers, même révision, sur toute machine. Un changement fait par un autre programme la change aussi.

| `finding` | Sens |
| --- | --- |
| `OK`, `PROBLEMS` | `state` : le jeu se construit, ou pas |
| `FOUND`, `NOTHING_FOUND` | `query` |
| `PREVIEW`, `CHANGED`, `NO_CHANGE` | `change` : montré, écrit, déjà ainsi |
| `UNDONE`, `REDONE`, `NOTHING_TO_UNDO`, `NOTHING_TO_REDO` | `undo`, `redo` |
| `ALREADY_DONE` | cette clé a déjà agi : rien n'est refait, `event` dit quoi |
| `CONFLICT` | le jeu a changé depuis la révision donnée ; rien n'est écrit, `since` dit ce qui s'est passé |
| `REVISION_NEEDED` | `--write` demande `--at` |
| `KEY_REUSED` | cette clé a servi à une autre demande |
| `BREAKS_GAME` | après ce changement `studio build` refuserait le jeu |
| `NOT_FOUND`, `BAD_REQUEST`, `UNKNOWN_PROPERTY`, `NOT_POSSIBLE`, `NOT_SAFE` | demande à corriger, `error` dit comment |
| `LINK`, `BROKEN_FILE`, `NOT_A_GAME`, `JOURNAL_DAMAGED`, `FILE` | un fichier à regarder |
| `BUSY` | une autre commande écrit depuis plus de dix secondes |

## Identités

Un `id` comme `oufjr2qy2` désigne un objet, pas une ligne. Il vient de ce que l'objet était quand il a été vu la première fois, puis `studio.ids` le garde à travers déplacements et nouveaux noms. Une copie reçoit un nouvel id. `studio.ids` se versionne avec le jeu ; il ne change pas la place.

Si un fichier est changé à la main ou par l'éditeur, un objet garde son id quand il n'y a pas de doute : il n'a pas changé, ou lui seul de son nom a bougé, ou lui seul a changé de nom à la même place. Sinon il reçoit un nouvel id, plutôt que celui d'un autre.

Ce qui est un objet :

| Dans | Objets | `set` accepte |
| --- | --- | --- |
| `maps/*.scene`, `models/*.scene` | chaque bloc | `Position`, `Size`, `Color` (#RRGGBB), `Turn` (quarts) |
| `maps/*.place` | chaque modèle posé | `Position`, `Turn`, `Model` |
| `ui/*.ui` | chaque élément écrit, et chaque `piece` | toute propriété du fichier ; `Settings` pour ceux d'une `piece` |
| `code/**/*Settings.blood` | chaque nombre, texte ou oui/non, nommé `Objects.Rocher.Gain` ou `Zones[Volcan].Price` | `Value` |
| jeu reçu de Roblox | chaque objet de la place | toute propriété que `studio/rbxl` sait écrire |

Le reste (scripts, sons, images, parties) se change dans son fichier.

Dans un jeu reçu de Roblox, un changement devient des lignes de `changes/studio.edit`, ou d'un fichier qui vient après les autres `.edit`. L'id vient du chemin dans `base/Place.rbxl` ; il reste le même après un envoi, qui remplace cette base. Si un objet est déplacé en ligne par quelqu'un d'autre, il reçoit un nouvel id.

## Opérations

### `state DOSSIER [--since CURSEUR] [--limit N]`

Ne change rien. Rend `branch`, `kind` (`forge` ou `roblox`), `files`, `objects`, `zones` et `classes` avec leur nombre, `undo`, `redo`, `problems` classés (`error`, `warning`, `note`) et `problems_total`, `cursor`. Avec `--since`, `since` contient les événements d'après ce curseur, `since_next` le curseur suivant s'il en reste, `outside` les fichiers changés par un autre programme.

### `query DOSSIER [filtres] [--limit N] [--after PLUS] [--full]`

Ne change rien. Les filtres s'ajoutent : `--id`, `--zone` (fichier, son nom court, ou dossier de la place), `--class`, `--name` (partie du nom, sans la casse), `--setting NOM` ou `NOM=VALEUR`, `--uses RESSOURCE`, `--near X Y Z RAYON`. `--zone` d'un jeu reçu est un chemin, `Workspace/Map`. 20 objets par réponse, 1000 au plus. `total` compte tout. Si `more` n'est pas nul, le donner à `--after` ; il ne vaut que pour sa révision. `--full` ajoute toutes les propriétés ; `--id` aussi.

### `change DOSSIER [--at RÉVISION] [--write] [--key CLÉ] [--drag GESTE] OPÉRATION`

Sans `--write`, montre ce qui changerait. Avec `--write --at RÉVISION`, tout est écrit ou rien. `changes` donne pour chaque objet `before` et `after` (20 au plus, `total` les compte).

| Opération | Effet |
| --- | --- |
| `move ID DX DY DZ` | déplace |
| `put ID X Y Z` | pose à cet endroit |
| `rename ID NOM` | change le nom, garde l'id |
| `set ID PROPRIÉTÉ VALEUR` | change un réglage, parmi ceux que `query --id` montre |
| `copy ID [DX DY DZ]` | copie, avec un nouvel id |
| `delete ID` | supprime |
| `add FICHIER CLASSE NOM X Y Z L H P` | ajoute `Part`, `SpawnLocation` ou `Seat` dans une carte `.scene` |
| `add FICHIER Model NOM X Y Z [QUARTS]` | pose un modèle dans un `.place` |
| `add PARENT CLASSE NOM [X Y Z [L H P]]` | jeu reçu : ajoute un objet, sauf un script |
| `into ID PARENT` | jeu reçu : change de parent ; `PARENT` est un id ou un chemin |

Sur un écran, `move ID DX DY` compte en pixels. Dans un jeu reçu, déplacer un modèle déplace ses blocs. `notes` dit ce qu'il faut savoir : fichier venu d'une fiche, script qui garde l'ancien nom, valeur qui n'a pas pu être copiée.

Plusieurs opérations en une fois : `--do "move ID 3 0 0" --do "delete ID"`, ou `--from FICHIER` (`-` pour l'entrée), une par ligne. Une valeur avec des espaces se met entre guillemets dans une ligne.

- `--key` : à donner par un programme qui peut perdre la réponse. La même demande avec la même clé n'agit qu'une fois.
- `--drag` : les changements qui se suivent avec le même geste s'annulent en une fois.
- Un conflit ne perd rien : relire, puis redemander à la nouvelle révision.

Annuler : `undo`.

### `undo DOSSIER [--at RÉVISION] [--key CLÉ]` et `redo`

Écrit tout de suite. Rend les octets d'avant le dernier changement, ou d'après. Marche après fermeture. Refuse avec `CONFLICT` si un autre programme a changé le même fichier depuis. 1000 changements au plus.

## Fichiers

- `studio.ids`, à versionner : les identités.
- `.studio/`, local, ignoré par Git : le journal. Le supprimer perd l'historique, pas le jeu.
- Une commande tuée pendant l'écriture est annulée ou finie par la suivante.

## Taille des réponses

Octets, mesurés sur la ligne de commande :

| | RoyaumeMine | Jeu reçu de 50 011 objets |
| --- | --- | --- |
| tous les objets, page après page | 75 029 | 5 835 010 |
| `state` | 919 | 1 074 |
| `query` sans filtre, 20 objets | 2 877 | 2 383 |
| `query` avec zone et nom | 1 397 | 394 |
| `query --near` | 717 | 379 |
| temps d'un `query` | 10 ms | 0,2 s |

## Limites

- `state` demande ses problèmes à `studio check`, lancé à côté. S'il manque, `CHECK_MISSING` le dit.
- Un changement fait par l'éditeur ou à la main n'est pas dans le journal. Il est vu (`CHANGED_OUTSIDE`) et jamais écrasé, mais `undo` ne sait pas le reprendre.
- Écrire plusieurs fichiers n'est d'un seul coup que pour les programmes qui passent par ici : un autre, qui lit au même moment sans le verrou, peut voir un fichier déjà changé et l'autre pas encore.
- Les éléments dans un `repeat` ou une `piece` changent partout où ils servent.
- Le journal garde tous ses événements ; rien ne les efface.

## Preuves

`blood test ops`, depuis `studio/`, avec `build/studio` et `build/bloodstudio-ops` à jour :

- `first_tests.blood` : un minerai de RoyaumeMine bouge de 3 studs, revient, repart ; la place construite, relue par `rbxlx`, n'a que ce changement ; les parties passent encore.
- `size_tests.blood` : même chose sur un jeu reçu de 50 001 objets ; après `undo`, la place est celle de départ, octet pour octet.
- `safe_tests.blood` : sept changements aller et retour, gestes, clés, seize programmes à la fois, commandes tuées, fichiers changés par un autre, et le même avis que `studio check` sur ce qui casse un jeu.
- `screen_tests.blood` : chaque élément de chaque écran des kits change seul.
