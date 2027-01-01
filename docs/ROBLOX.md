# Récupérer, modifier et mettre à jour un jeu Roblox existant

Ce document est le contrat commun des agents. Les signatures sont dans `studio/rbxl`, `studio/rbxlx`, `studio/project` et `studio/cloud`.

## Le dossier d'un jeu existant

```
studio.game                    name MonJeu
                               place 123456        (facultatif)
                               version 17          (dernière version reçue)
base/Place.rbxl                fichier d'origine, jamais modifié à la main
tree.txt                       liste des objets, pour lire et chercher ; générée
src/<chemin>/Nom.server.luau   Script
src/<chemin>/Nom.client.luau   LocalScript
src/<chemin>/Nom.luau          ModuleScript
                               ou .blood au lieu de .luau : voir « Scripts en Blood »
changes/*.edit                 modifications des autres objets
code/ maps/ models/ ui/ …      ajouts en Blood, comme un jeu neuf
```

Le jeu final est **base + src + changes + ajouts en Blood**. Sans changement, le résultat est identique à l'origine, octet pour octet. Un type inconnu est conservé tel quel.

`tree.txt` contient une ligne par objet : chemin, tabulation, classe. Un chemin s'écrit `Workspace/Map/Door[2]` (deuxième `Door` du même parent). `/ [ ] %` et les octets de contrôle d'un nom sont écrits `%2F`, etc. Un script qui contient des enfants garde le même nom de fichier ; ses enfants vont dans un dossier `Nom/`. Deux scripts de même chemin de fichier : le second devient `Nom[2].server.luau`. Une classe de script dont `RunContext` change le comportement reste une `Script`. Un script supprimé de `src` est supprimé du jeu ; un fichier nouveau crée un script, et les dossiers absents deviennent des `Folder`.

## Scripts en Blood

`studio convert DOSSIER` réécrit les scripts de `src/` en Blood exact (`docs/CONVERSION.md`). `build`, `push`, `play`, `make`, `pull`, `sync` et `share` acceptent les deux écritures.

- Un script Blood qui dit encore la même chose que l'original garde le texte Luau d'origine : `build` juste après `convert` redonne `base/Place.rbxl`, octet pour octet. Un commentaire changé dans le fichier Blood (sauf `//!…`, qui compte comme du code) reste donc dans ce fichier et n'arrive pas dans le jeu tant que le code ne change pas.
- Une erreur donne le fichier Blood et sa ligne : `line 12: …`.
- `Nom.luau` et `Nom.blood` ensemble : erreur, il faut en garder un. Seule exception, une conversion interrompue : relancer `convert` la termine.
- `pull` : un script Blood non modifié ici suit la nouvelle version, en Blood, ou en Luau si elle n'est pas convertible. Un code ou un commentaire modifié ici alors que le script a changé en ligne est un conflit, sauf si les deux programmes sont les mêmes. Un script nouveau en ligne arrive en Luau ; relancer `convert`.
- Retour en Luau : `studio convert DOSSIER --to luau`. Un script non modifié retrouve son texte d'origine.

## Un fichier `changes/*.edit`

Une commande par ligne, fichiers appliqués par ordre alphabétique :

```
# commentaire
set Workspace/Map/Door Transparency 0.5
set Workspace/Map/Door Size 4 8 1
set Workspace/Map/Door Material:Enum 256
add Workspace/Map Part Lamp
remove Workspace/Map/OldWall
move Workspace/Map/Chair Workspace/Furniture
rename Workspace/Map/Chair Bench
```

Un nom avec une espace se met entre guillemets, `"Workspace/My Map"`. `Propriété:Type` précise le type d'une propriété absente. Chaque erreur donne le fichier et la ligne. `%XX` est accepté pour tout octet d'un chemin ou d'un nom.

Ordre : base, puis `src`, puis `changes`, ligne à ligne. Un chemin désigne l'arbre à cet instant. L'indice `[2]` suit l'ordre des frères. `remove` d'un modèle qui contient des scripts de `src` est accepté, et un script renommé garde son fichier. `Size` atteint la colonne stockée `size`. La couleur d'un bloc est `Color3uint8`.

## Forme texte des valeurs

`string` texte échappé avec `\n \r \t \\` et `\xNN` ; `bool` true/false ; `int32 int64 float32 float64` nombre le plus court qui redonne la même valeur ; `Vector2 Vector3 UDim UDim2 Color3 NumberRange Rect` nombres séparés par une espace ; `Color3uint8` #RRGGBB ; `BrickColor Enum` nombre ; `CFrame` 12 nombres : position puis rotation par lignes ; `Ref` chemin, ou `nil` ; `ColorSequence`, `NumberSequence`, `Font`, `Content`, `Ray`, `Faces`, `Axes`, `PhysicalProperties`, `OptionalCFrame` : voir `studio/rbxl/README.md` ; `ColorSequence` `temps r g b enveloppe` répété ; `NumberSequence` `temps valeur enveloppe` répété ; `Font` `poids style famille` ; `Content` adresse échappée comme un texte, vide pour aucun contenu ; `SharedString` (dont `Tags`), `UniqueId` et les autres : `?`, non modifiables.

Après `add`, une colonne déjà présente prend la valeur par défaut du type, et `properties` et `kind` la listent. Celui qui ajoute pose les valeurs utiles de la classe.

## Les commandes

| Commande | Effet |
| --- | --- |
| `studio import FICHIER.rbxl DOSSIER` | Crée le projet à partir d'un fichier local. |
| `studio pull DOSSIER [PLACE_ID]` | Première fois : télécharge le jeu. Ensuite : reçoit la nouvelle version sans écraser le travail local. |
| `studio assets DOSSIER` | Télécharge les formes 3D et les images du jeu qui manquent sur cette machine, hors du projet (`docs/RENDU.md`). Lecture seule. |
| `studio convert DOSSIER [--to luau]` | Réécrit les scripts de `src/` en Blood, ou de nouveau en Luau. |
| `studio convert FICHIER` | Écrit la conversion d'un seul script sur la sortie standard. |
| `studio build DOSSIER` | Écrit `build/NOM.rbxl`. |
| `studio push DOSSIER` | Montre le brouillon qui partirait ; `--yes RÉVISION` l'envoie. |
| `studio push DOSSIER --live PLACE_ID` | Montre ce que les joueurs recevraient et perdraient, et la commande exacte. N'envoie rien. |
| `studio push DOSSIER --live PLACE_ID --yes RÉVISION` | Publie ce qui a été montré. Refusé si le jeu ou la version a changé depuis. |
| `studio share DOSSIER` | Montre ce qui irait sur Git ; `--yes RÉVISION` l'envoie. |
| `studio versions DOSSIER` | Donne la dernière version en ligne, et les vingt dernières avec leur date. |
| `studio rollback DOSSIER VERSION PLACE_ID` | Montre ce qui reviendrait et ce que les joueurs perdraient ; `--yes RÉVISION` remet cette version. |
| `studio compte …` | La clé, ce qu'elle peut faire, les expériences, le lien avec un jeu : [`studio/compte`](../studio/compte/README.md). |

Sorties JSON sur une ligne : `{"ok":true,...}` ou `{"ok":false,"error":"..."}`. Détail :

- `build` : `{"ok":true,"game":"NOM","output":"build/NOM.rbxl","changes":["Workspace/Door Transparency"],"issues":[]}` ; en erreur, `ok:false` et `issues` `[{path,message}]` ou `error`.
- `sync` : suit Git, reconstruit `build/NOM.rbxl`, répond `{"ok","message","revision"}`.
- `convert` : `{"ok":true,"converted":180,"kept":[{"path","line","reason"}]}` ; `converted` compte les scripts changés par cet appel, `kept` ceux qui restent tels quels. Deux versions différentes d'un script : `ok:false` et `conflicts`, rien n'est écrit.
- `versions` : `{"ok":true,"place":"ID","online":N,"local":N,"versions":[{"version":N,"made":"DATE","live":true}]}` ; `live` : vue des joueurs.
- `pull`, `push` et `rollback` : `{"ok":true,"version":N}`. Conflit de `pull` : `{"ok":false,"error":"…","conflicts":["chemin"]}`.

- Sans accord, `push`, `push --live`, `rollback` et `share` : `{"ok":false,"status":"approval_required","would","lost","changes","revision","command"}`, sortie 2, rien n'est parti. `lost` vaut `null` si le jeu en ligne n'a pas pu être lu. La révision dit aussi ce qui est permis : l'accord d'un brouillon ne publie pas.

Codes : 0 réussi, 1 fichier ou réseau, 2 sources à corriger ou conflit.

Si la réponse d'un `push` ou d'un `rollback` se perd, rien ne repart avant d'avoir demandé à Roblox : la même commande compare les versions en ligne à ce qui était parti, et répond « C'est arrivé », « n'était pas arrivé » (elle renvoie alors) ou « Pas encore sûr », avec le temps à attendre (dix minutes au plus). Roblox peut avoir réécrit la place : l'ordre, les valeurs habituelles et les services vides qu'il ajoute ne comptent pas ; `added_by_roblox` nomme ce qui ne peut pas être jugé d'ici. Toute autre différence est dans `differences`, et rien n'est renvoyé. Trace : `build/push.attente`, `build/rollback.attente`.

`push` s'arrête si la version en ligne n'est plus celle de `studio.game`, si `build` a une erreur, ou si le jeu contient une classe que Roblox demande de publier depuis Studio (`PartOperation` et ses dérivées, `SurfaceAppearance`, `EditableImage`, `EditableMesh`, `BaseWrap` et ses dérivées). Il liste les changements avant l'envoi.

## La clé

Lue dans la variable `ROBLOX_API_KEY`, sinon dans le fichier que `studio compte cle` ou la page « Compte Roblox » de la fenêtre garde sur l'ordinateur de la personne, hors du dépôt : voir [`studio/compte`](../studio/compte/README.md). Jamais dans un argument, un fichier du dépôt, un journal ou un message d'erreur. **Aucun agent du swarm n'a de clé et aucun ne contacte Roblox.** Seul le chef fait l'essai réel, avec l'accord du propriétaire.

`studio.game` peut dire à quelle expérience le jeu appartient : `place NUMÉRO`, que les envois suivent, et `universe NUMÉRO`, que `studio compte lier` ajoute et que `studio compte essaie` lit pour dire si la clé a le droit sur ce jeu. Ce sont des numéros publics.

## Jouer et faire la publicité d'un jeu existant

`studio play` et `studio make` marchent aussi sur un projet avec `base/`. Les
fichiers `play/`, `images/`, `sounds/` et `videos/` ne vont jamais dans le jeu.
Un script illisible est signalé, les autres continuent. Le simulateur n'a pas
de physique : voir `studio/sim/README.md`.

## Ajouts Blood

`base/added.txt` et `base/added.rbxlx` retiennent ce que le dernier envoi a
ajouté. Un ajout que personne n'a touché suit ses fichiers Blood. Un ajout
modifié en ligne appartient au jeu : il est gardé, et `studio build` refuse tant
que le fichier Blood du même nom existe encore.
