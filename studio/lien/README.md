# lien : un fichier enregistré arrive dans Roblox Studio ouvert

```sh
build/studio lien games/Mine              # Ctrl C pour arrêter
build/studio lien games/Mine --retour     # ce qu'on déplace là-bas revient dans le jeu
build/studio lien games/Mine --json       # une ligne de JSON par événement, pour un programme
build/studio lien MON_PROJET_ROJO         # un projet Rojo, sans Rojo
```

Il faut le plugin Rojo 7.7 dans Roblox Studio : c'est celui que beaucoup ont déjà, nous n'en écrivons pas. La commande donne l'adresse à coller dans la case de l'adresse, sans `http://` : `127.0.0.1:34872/CLÉ`. Laisser la case du port comme elle est, puis Connect. La clé reste la même pour tous les jeux de la personne : une seule fois suffit, le plugin retient l'adresse pour chaque place.

À chaque enregistrement (script, carte, écran, lumière, réglage), seuls les objets et les propriétés qui ont changé partent. Une faute n'efface rien : Roblox Studio garde la version d'avant, et la faute est dite avec son fichier et sa ligne.

## Ce qui revient avec `--retour`

Le plugin doit avoir son option « Two-way sync ». Chaque geste devient un `studio change` signé `roblox-studio` ; `studio undo JEU --by roblox-studio` le rend, et un objet traîné longtemps est un seul geste.

| Dans Roblox Studio | Dans le jeu |
| --- | --- |
| un bloc d'une carte : place, angle, taille, couleur, matière, transparence, nom en un mot | sa ligne de `.scene` |
| un modèle posé, déplacé ou tourné en entier | sa ligne de `.place` |
| un élément d'écran : `Position`, `Size`, `BackgroundColor3`, `TextColor3`, `Visible` | son élément de `.ui` |
| un jeu reçu de Roblox : toute propriété faite de nombres, d'un oui ou non, d'une couleur | `changes/` |

Tout le reste est dit, jamais deviné : un objet ajouté ou retiré, un script écrit là-bas, un seul bloc d'un modèle posé, ce qui est fait par une `piece` d'écran. Sans `--retour`, rien n'est écrit.

## Ce qui ne passe pas

- Le relief d'un `Terrain` et les formes d'une union : aucun plugin ne peut les écrire. La commande le dit à l'ouverture ; il faut rouvrir la place.
- La forme d'un `MeshPart` passe par un petit fichier Roblox que le plugin demande tout seul (`/api/serialize`).
- Comme avec Rojo, à la connexion le plugin propose de retirer ce qui a été ajouté à la main **dans** un dossier du jeu (`Workspace/Arena`) : lire sa liste avant d'accepter. Ce qui est posé directement dans `Workspace` reste.

## Le nom des objets

Sur le fil, un objet connu de `studio state` porte son id, lettre par lettre en hexadécimal, puis des zéros : `oufjr2qy2` est `6f75666a723271793200000000000000` (`wire_of`, `known_of`). Un objet sans id commence par 8 ou plus. Un objet garde son nom tant que le lien est ouvert, même déplacé ou renommé à la main.

## Sûr

- Un seul port, sur 127.0.0.1. `Host` et `Origin` doivent être cet ordinateur ; sans la clé, la réponse est « Not Found », comme si rien n'écoutait.
- La clé est dans `~/.config/blood-studio/lien`, fermée aux autres comptes. Supprimer ce fichier en fait une autre.
- Rien de ce qui arrive n'est exécuté ni ouvert : `/api/open` est refusé. Rien n'est publié.

## Mesures

Quatre cœurs, `blood test lien -k twenty --show-output` :

| | 20 287 objets |
| --- | --- |
| de la commande lancée au jeu entier reçu | 1,2 à 1,4 s |
| un script enregistré, jusqu'au plugin | 20 à 130 ms : au plus 100 ms avant de voir le fichier, puis 20 à 30 |
| une carte enregistrée | 0,4 à 0,7 s |

Un jeu de 3 100 objets : 0,1 s dans tous les cas. Au repos : 0,4 % d'un cœur et 19 Mio. Au-dessus de 5 000 objets, les scripts partent d'abord, faits seuls ; le jeu entier est refait derrière et corrige s'il le faut.

## Preuves

`blood test lien`, avec `build/studio` et `bash tools/build-tools.sh lien` à jour. Un faux plugin, écrit en Blood d'après le protocole 5 (`src/web/interface.rs`, `api.rs`, `origin.rs` de Rojo, révision `8c3278c4`, lus et non copiés : Rojo est MPL-2.0), parle au vrai programme :

- `thousand` : plus de mille changements en vingt-trois enregistrements, une coupure, une reprise au bon numéro, une faute ; à la fin chaque objet et chaque propriété sont ceux de la place construite.
- `hands`, `received` : ce qui bouge revient, un seul `undo` rend les mêmes octets.
- `doors` : autre ordinateur, autre page, sans clé, messages faux, port déjà pris.
- `witness` : `rojo serve` 7.7.1 sert le même projet et dit la même chose. S'il manque, l'épreuve écrit `IGNORÉ`.
- `crowd` : vingt mille objets.

**Personne n'a encore essayé avec le vrai plugin dans le vrai Roblox Studio.** À essayer, en trois gestes : lancer `studio lien JEU` et coller l'adresse dans le plugin ; changer une ligne d'un script et la voir arriver ; avec `--retour`, déplacer un rocher et lire sa ligne dans la carte.

| Fichier | Rôle |
| --- | --- |
| `serve.blood` | le port, les réponses, l'envoi |
| `door.blood` | HTTP, websocket, qui peut entrer |
| `tree.blood` | le jeu en objets, et ce qui change de l'un à l'autre |
| `value.blood`, `names.blood`, `msgpack.blood` | valeurs, noms de propriétés, octets |
| `build.blood` | les fichiers surveillés, la place refaite, les ids |
| `back.blood` | le retour |
