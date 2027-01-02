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

## Beaucoup d'objets, une commande

```sh
build/studio change games/Mine --nom Souche move 3 0 0                    # montre combien, et lesquels
build/studio change games/Mine --nom 'Souche*' --zone Clairiere --write rotate 90
build/studio change games/Mine --matiere Wood --write set Color marron
build/studio change games/Mine --pareils Planche_1 --write repeat 3 0 2 0
build/studio change games/Mine --write set Sol_Clairiere Color rouge      # un nom seul de sa sorte suffit
build/studio undo games/Mine                                              # tout le groupe d'un coup
```

Ce que fait un groupe entier :

| Opération | Effet |
| --- | --- |
| `ground` (`sol`) | chaque objet descend, ou remonte, sur ce qui est dessous : le plus haut dessus qui ne dépasse pas son sommet, à l'aplomb de son milieu. Les objets choisis descendent du plus bas au plus haut : deux murs l'un sur l'autre le restent. Un toit au-dessus ne compte pas, un objet enterré ressort, ce qui est invisible ne porte rien. Sans sol dessous, il reste, et `notes` le dit |
| `align x\|y\|z [low\|middle\|high, ou un nombre]` (`aligne`) | même milieu, même bord, ou cette place |
| `spread [x\|y\|z]` (`repartis`) | le même écart entre les milieux ; le premier et le dernier restent. Sans lettre : le plus long côté |
| `replace NOM` (`remplace`) | un modèle posé, une pièce posée ou un bloc devient cet autre, à la même place et au même angle, le pied à la même hauteur. Jeu reçu : une copie de cet objet, tournée pareil, prend la place |

Un groupe est mesuré par ses vrais blocs, modèles et pièces compris. Un bloc d'une carte ne devient pas un modèle : les deux ne sont pas dans le même fichier, et c'est dit.

| Option | Choisit |
| --- | --- |
| `--nom NOM` | ce nom entier ; `*` est n'importe quel texte : `'Souche*'`. Dans une pièce, `Pente` trouve aussi `Toit/Pente` |
| `--pareils ID` | même classe et même nom que cet objet, sans le numéro de la fin : `Souche_12` et `Souche3`. Un nom va aussi |
| `--matiere Wood` | cette matière de Roblox |
| `--couleur rouge` | cette couleur exacte, en mot ou `#RRGGBB` |
| `--zone`, `--class`, `--name`, `--tag`, `--setting`, `--uses`, `--near`, `--where`, `--depth` | comme dans `query` |

- Elles s'ajoutent, et sont les mêmes dans `query`, `change` et les outils MCP. Dans `--where` : `nom:`, `pareils:`, `matiere:`, `couleur:`. `--name` prend un morceau de nom, `--nom` le nom entier ; `--where 'nom:""'` les objets sans nom.
- Dans un jeu reçu, un objet choisi à l'intérieur d'un autre objet choisi suit celui qui le tient : il n'est pas déplacé deux fois.
- L'opération s'écrit alors **sans ID** : `move DX DY DZ`, `rotate DEGRÉS`, `set RÉGLAGE VALEUR`, `rename NOM`, `copy`, `repeat FOIS DX DY DZ`, `remove`, `into PARENT`.
- `chosen` dit combien, sous quels noms, dans quels fichiers ; `changes` montre les vingt premiers. Au-delà, `select` n'en donne que vingt, et `select_total` les compte.
- Un seul évènement, un seul `undo`. Le journal garde ce qui a été demandé : `move 3 0 0 --nom Souche`.
- Avec `--at R`, le choix est celui de la révision R : un arbre ajouté depuis par un autre ne bouge pas.
- Un ID peut être un nom si un seul objet le porte, ou `'Souche*'`. S'ils sont plusieurs : `WHICH`, avec dans `which` chacun et sa place, et dans `next` la commande qui les prend tous.
- `rotate` tourne chaque objet sur lui-même, autour de la verticale ; un modèle reçu de Roblox tourne en entier, sur son pivot ou son milieu.
- Une couleur est `#RRGGBB`, ou un mot : `rouge`, `bleu`, `red`… les mêmes que dans une fiche.

Un groupe s'écrit en une passe dans chaque sorte de fichier, puis le vrai lecteur dit ce que vaut le texte : tout autre objet doit être le même, sinon rien n'est gardé. `mass_tests.blood` compare chaque geste avec le même fait objet par objet : même texte, à l'octet près. Temps du programme entier, le meilleur de sept, sur 4 cœurs sans autre travail :

| | Jeu d'ici | Jeu reçu |
| --- | --- | --- |
| `query --nom Souche`, 10 000 objets | 25 ms | 32 ms |
| `change`, un objet sur 10 000 | 80 ms | 65 ms |
| `change`, 5 000 objets sur 10 000 | 73 ms | 93 à 104 ms (suppression : 110 ms) |
| `change`, 20 000 objets sur 40 000 | | 440 à 550 ms (suppression : 390 ms) |
| `studio build` juste après | | 8 ms, et 33 ms pour 40 000 objets |
| 1 500 blocs d'une carte `.pieces` | 32 ms (avant : 6,3 s) | |
| 1 500 éléments dans six écrans | 173 ms | |
| 1 500 blocs d'une carte qui a vingt pistes | 25 ms | |

Dans un jeu reçu, chaque changement construit la place et la relit, pour prouver que `studio build` ferait la même chose. Cette preuve n'est payée qu'une fois : la place construite reste dans `build/garde/place`, avec l'empreinte du fichier d'origine, de `src/`, de `changes/` et des deux programmes. La commande suivante et `studio build` la prennent si tout cela est pareil au bit près ; abîmée, coupée ou d'un autre jeu, elle est refaite. Effacer `build/garde` ne change que le temps.

### La révision prise toute seule

Sans `--at`, `--write` passe si **personne d'autre n'a écrit** depuis la dernière lecture de ce `--by` : un `query`, un `state`, un aperçu, ou sa dernière écriture. Sinon `REVISION_NEEDED`, qui dit qui a écrit et quoi relire ; rien n'est écrit. Un fichier changé à la main compte comme quelqu'un d'autre. Un refus ne compte pas comme une lecture. Chaque agent doit donc donner son nom, par `--by` ou `STUDIO_BY` : sans nom, tous sont la même personne. Les lectures sont dans `.studio/reads/`.

## Changer un grand jeu

Une chose change dans tous les fichiers à la fois. Sans `--write`, tout est montré : chaque ligne avant et après, et les lignes dont l'outil n'est pas sûr. Un seul `undo` rend les mêmes octets.

```sh
build/studio renomme games/Mine "Pioche en fer" "Pioche en acier"      # montre
build/studio renomme games/Mine Or Argent --at R --write               # écrit
build/studio risque games/Mine Monnaie.take                            # avant de toucher : qui s'en sert, quelle partie le montre
```

| Commande | Ce qu'elle fait |
| --- | --- |
| `renomme JEU ANCIEN NOUVEAU [genre=…] [avec=FICHIER:LIGNE]` | une monnaie, un article, un animal, une zone, un objet, un ennemi, une machine, un circuit… ; un script ; une fonction ou un réglage (`Monnaie.take`, `MonnaieSettings.Start`) ; un écran ou un de ses éléments (`Boutique.Panel.Rows`) ; un attribut ; un bloc ; un objet reçu de Roblox |
| `deplace JEU SCRIPT OÙ` | change un script ou un dossier de place et répare chaque `require` ; `OÙ` : `code/shared`, `ReplicatedStorage/Commun`, ou tout le nouveau chemin |
| `sortir JEU SCRIPT:FONCTION[,AUTRE] MODULE [dans=shared]` | la fonction devient un module, avec ce qu'il lui faut ; une valeur qui reste est donnée à chaque appel ; refusé (`NOT_SAFE`) si une valeur qui change existerait alors deux fois |
| `fusionne JEU SCRIPT:F AUTRE:G MODULE [dans=shared]` | deux fonctions pareilles à quelques valeurs près deviennent une seule ; ces valeurs deviennent ses paramètres. `fusionne JEU MODULE COPIE` : deux modules identiques |
| `reglage JEU FICHIER:LIGNE NOM [valeur=N]` | un nombre devient un réglage nommé, partout où il sert à la même chose : même propriété, ou même place dans la même fonction |
| `inutile JEU [--full]` | ce que plus rien n'emploie : scripts, modèles, sons, images, écrans, réglages ; avec `--full`, les fonctions |
| `retire JEU NOM…` | enlève un fichier que rien n'emploie ; refuse, et dit qui s'en sert, sinon |
| `doublons JEU` | les fonctions écrites plusieurs fois, les plus coûteuses d'abord |
| `risque JEU NOM` | chaque endroit qui en dépend, les scripts touchés de plus loin (`through`), les parties qui jouent ces fonctions (`shown_by`), et celles qu'aucune partie ne joue (`never_played`) |
| `textes JEU ANCIEN NOUVEAU [dans=…] [mot=oui] [nom=oui] [avec=FICHIER:LIGNE]` | un texte que lit le joueur, ou un commentaire, dans les scripts, la fiche, les écrans, les dialogues et les parties ; dans un jeu reçu, aussi les textes des objets (`Text`, `PlaceholderText`, `ActionText`, `ObjectText`…), les `StringValue` et les attributs. Sans NOUVEAU : où il est. `dans=` : `code`, `src`, `ui`, `dialogues`, `play`, `fiche`, `place` ou un fichier ; `mot=oui` : le mot entier |
| `ecris JEU FICHIER NOUVEAU --at R` | le nouveau texte d'un fichier lu à la révision R, réuni avec ce que les autres ont écrit depuis |

Tout marche sur un jeu d'ici et sur un jeu reçu de Roblox, en Luau comme en Blood. `change JEU --do "renomme Or Argent"` fait la même chose, donc le serveur MCP aussi.

- **Un nom, un mot de script, un texte : trois commandes.** `renomme` change le nom d'une chose partout où il la désigne, sauvegardes comprises. `studio code JEU rename` change un mot d'un script là où il veut dire la même chose. `textes` change des lettres entre guillemets ; « Acheté », écrit dans un réglage et attendu par huit lignes de parties, n'est un nom pour aucun des deux autres. Il refuse un texte qui est aussi le nom d'une chose et donne la commande `renomme` ; il laisse les mots du programme, et les montre dans `uncertain`.
- **Un nom n'est pas un texte.** `WaitForChild("Lave")`, `["Lave"]`, `.Name == "Lave"`, une étiquette, le nom d'un attribut, un ordre de partie : `textes` n'y touche jamais, même avec `nom=oui`. Un mot seul dont rien ne dit s'il est lu (`{ part = "Lave" }`) reste, et `uncertain` le montre ; `avec=` le prend. Mesuré sur trois jeux reçus : 1 056 mots changés un par un, aucun nom pris pour un texte ; six parties attendaient un texte que l'outil avait laissé, et dit.
- **Sûr ou dit.** Un mot change quand sa place dit ce qu'il est. Les autres sont dans `uncertain`, avec la raison ; `avec=FICHIER:LIGNE` en prend un. `notes` compte le même mot dans les scripts qui ne parlent jamais de cette chose.
- Un nom qui désigne plusieurs choses est refusé (`WHICH`) avec la liste ; ajouter `genre=…`, ou écrire son chemin.
- **Ce que les joueurs possèdent suit** : une ligne de `Before` dans `SauvegardeSettings` mène l'ancien nom au nouveau, et la fiche reçoit `avant ANCIEN NOM`. `studio game JEU` refait alors le même jeu.
- **Le jeu obéit encore à sa fiche** : ce que le studio avait écrit (`studio.made`), les retouches qui attendent, `monde.world` et un tableau `articles` prennent le même nom, dans le même événement. Un prix changé ensuite dans la fiche arrive, et seul ce qui a été fait à la main reste une retouche. Un tableau n'a pas de colonne pour l'ancien nom : sa ligne `avant` reste dans la fiche quand il est relu.
- Un circuit est aussi une zone : les deux listes changent ensemble. Les modèles d'une machine ou d'un ennemi (`Bouton_Presse`, `Lieu_Slime`) changent de nom avec lui.
- Une fonction sortie doit être le même programme à sa nouvelle place : les deux arbres sont comparés. En Blood, `Banque.donne(p)` change de sens quand `Banque` est reçue en paramètre ; l'outil écrit alors `(Banque.donne)(p)`.
- Un script envoyé aux joueurs ne peut pas dépendre d'un module caché sur le serveur : refusé, avec la ligne.
- `risque` joue les parties sur une copie ; rien n'est écrit dans le jeu.
- `--why "pour quoi"` garde l'intention. Un `CONFLICT` cite la ligne de départ, les deux nouvelles, et ce que chacun voulait.

### Deux personnes dans le même script

`ecris` réunit ligne par ligne, puis vérifie l'ensemble. Un nom changé par quelqu'un entre-temps (`renomme`, `deplace`) change aussi dans le texte qui arrive. C'est refusé quand les deux touchent la même ligne, quand l'un retire un nom que l'autre emploie, quand les deux déclarent le même, ou quand un `require` ne mène plus nulle part.

### Ce que cela ne fait pas

- Un nom fabriqué pendant le jeu (`"Attaque" .. genre`) n'est pas suivi ; `inutile` le voit et ne dit pas « sûr ».
- Une variable dont le nom est déclaré deux fois dans un script n'est pas suivie.
- `Before` ne sait suivre que ce que le kit `sauvegarde` connaît. La clé d'une sauvegarde faite à la main n'est jamais changée : elle est dans `uncertain`.
- `langues/`, `films/`, `pixels/` et `tenues/` ne sont pas lus : après un nouveau nom, relancer `studio lang JEU`.
- `Monnaie`, `Monnaie.give` et l'attribut `OpenPanel` gardent leur nom : les parties les emploient (`give`, `open`).
- Déplacer une zone entière de la carte reste un `change move` de ses objets, donnés par `query --zone`.
- Un fichier de kit qui change de nom ou de place n'est plus reconnu par `studio add --update` ; la réponse le dit.
- `inutile` ne sait pas si une page d'aide ou une personne se sert d'un fichier ; un écran sans script est montré, jamais dit sûr.

## À plusieurs

Une écriture à une vieille révision est faite si personne n'a touché la même chose depuis.

```sh
build/studio change games/Mine --at R --write --by ana move oufjr2qy2 3 0 0       # CHANGED
build/studio change games/Mine --at R --write --by bob set o3bn5w7ka Text Sac     # CHANGED aussi, à la même révision R
build/studio undo games/Mine --by ana                                             # rend le sien, garde celui de bob
```

- La même chose, c'est le même objet et la même propriété. Supprimer un objet touche toutes ses propriétés et ce qu'il contient.
- La demande est rejouée sur le jeu de sa révision et sur celui de maintenant. Elle doit y faire la même chose, sinon `CONFLICT` : une copie d'un objet déplacé entre-temps est refusée.
- `BREAKS_GAME` se juge sur le résultat réuni : deux changements justes peuvent enlever ensemble les deux derniers départs.
- Après une écriture réunie, `asked_at`, `since_total` et `since` (les dix derniers) disent ce que les autres ont fait. Un `CONFLICT` nomme l'objet, la propriété, et qui l'a changée quand le journal le sait.
- Son propre travail ne gêne personne : avec `--by`, ce que NOM a changé seul depuis la révision donnée n’est pas un conflit pour NOM.
- Un endroit réservé par un autre (`build/studio ensemble take`) est refusé : `HELD`, avec son nom et sa tâche. Resté sans travail trop longtemps, il est libre.
- `--strict` refuse dès que quelque chose a changé, même ailleurs. À mettre quand la demande dépend de tout le jeu : un outil qui place des arbres là où il n'y a rien.
- Un fichier changé sans passer par ici n'est pas dans le journal : ce qui touche ce fichier est refusé, le reste passe.

## Réponse

Une ligne de JSON, toujours avec : `schema` (1), `ok`, `op`, `source` (`local_files`), `project`, `revision`, `finding`, `evidence` (chemins dans le jeu), `next` (la commande utile suivante, ou vide). Un refus a aussi `error`, une phrase. `folder` est le dossier réel du jeu : deux copies identiques ont le même nom et la même révision, et seul lui les distingue. Une révision lue dans l'une vaut dans l'autre tant que leurs fichiers sont les mêmes ; sinon, `CONFLICT`. Codes : 0 fait, 1 fichier inaccessible, 2 refusé.

`revision` résume le contenu de tous les fichiers du jeu : mêmes fichiers, même révision, sur toute machine. Un changement fait par un autre programme la change aussi.

| `finding` | Sens |
| --- | --- |
| `OK`, `PROBLEMS` | `state` : le jeu se construit, ou pas |
| `FOUND`, `NOTHING_FOUND` | `query` |
| `PREVIEW`, `CHANGED`, `NO_CHANGE` | `change` : montré, écrit, déjà ainsi |
| `UNDONE`, `REDONE`, `NOTHING_TO_UNDO`, `NOTHING_TO_REDO` | `undo`, `redo` |
| `ALREADY_DONE` | cette clé a déjà agi : rien n'est refait, `event` dit quoi |
| `CONFLICT` | la même chose a changé depuis la révision donnée, ou le journal ne connaît pas cette révision ; rien n'est écrit, `error` dit quoi, `since` ce qui s'est passé |
| `REVISION_NEEDED` | quelqu'un d'autre a écrit depuis la dernière lecture de ce nom : relire, ou donner `--at` |
| `KEY_REUSED` | cette clé a servi à une autre demande |
| `BREAKS_GAME` | après ce changement, ou cette annulation, `studio build` refuserait le jeu |
| `NOT_FOUND`, `BAD_REQUEST`, `UNKNOWN_PROPERTY`, `NOT_POSSIBLE`, `NOT_SAFE` | demande à corriger, `error` dit comment |
| `WHICH`, `TAKEN`, `NOT_SAME` | ce nom désigne plusieurs choses (pour `change`, `which` les donne) ; il est déjà pris ; ces deux fonctions ne sont pas la même |
| `TOO_BIG` | un fichier dépasse ce qui est lu : 1 Mio, 8 pour un script de `src/`, 8 pour `changes/`, 32 pour `studio.kits` et `studio.made`, 64 pour un modèle entier, 256 pour la place ; `error` dit sa taille |
| `NOT_LAST` | `undo` : un éditeur, une main ou Git a écrit après cette commande ; rien n'est rendu |
| `LINK`, `BROKEN_FILE`, `NOT_A_GAME`, `JOURNAL_DAMAGED`, `FILE` | un fichier à regarder |
| `HELD` | quelqu’un a réservé ce fichier ; rien n’est écrit, `error` dit qui et pourquoi |
| `BUSY` | une autre commande écrit depuis plus de 45 secondes ; `error` dit qui et quoi |

## Identités

Un `id` comme `oufjr2qy2` désigne un objet, pas une ligne. Il vient de ce que l'objet était quand il a été vu la première fois, puis `studio.ids` le garde à travers déplacements et nouveaux noms. Une copie reçoit un nouvel id. `studio.ids` se versionne avec le jeu ; il ne change pas la place.

Si un fichier est changé à la main ou par l'éditeur, un objet garde son id quand il n'y a pas de doute : il n'a pas changé, ou lui seul de son nom a bougé, ou lui seul a changé de nom à la même place. Sinon il reçoit un nouvel id, plutôt que celui d'un autre.

Ce qui est un objet :

| Dans | Objets | `set` accepte |
| --- | --- | --- |
| `maps/*.scene`, `models/*.scene` | chaque bloc | `Position`, `Size`, `Color` (#RRGGBB), `Turn` (quarts) ou `Angle` (RX RY RZ, degrés), `Shape` (block, ball, cylinder, wedge, corner), `Transparency` (0 à 1), `Material` (nom Roblox) |
| `maps/*.place` | chaque modèle posé | `Position`, `Turn` ou `Angle`, `Model` |
| `maps/*.pieces`, `pieces/*.piece` | chaque objet écrit et chaque pose ; un nom dans un autre est son chemin, `Toit/Pente` | `Position`, `Angle`, `Size`, `Name`, `Piece`, chaque réglage de la pièce, toute propriété ; l'intérieur d'une pose, ici seulement : `Toit/Pente.Color bleu`, `Cheminee enleve` ; une valeur vide rend à la pièce |
| `ui/*.ui` | chaque élément écrit, et chaque `piece` | toute propriété du fichier ; `Settings` pour ceux d'une `piece` |
| `code/**/*Settings.blood` | chaque nombre, texte ou oui/non, nommé `Objects.Rocher.Gain` ou `Zones[Volcan].Price` | `Value` |
| jeu reçu de Roblox | chaque objet de la place | toute propriété que `studio/rbxl` sait écrire |

Le reste (scripts, sons, images, parties) se change dans son fichier.

Dans un jeu reçu de Roblox, un changement devient des lignes de `changes/studio.edit`, ou d'un fichier qui vient après les autres `.edit`. L'id vient du chemin dans `base/Place.rbxl` ; il reste le même après un envoi, qui remplace cette base. Si un objet est déplacé en ligne par quelqu'un d'autre, il reçoit un nouvel id.

## Opérations

### `state DOSSIER [--since CURSEUR] [--limit N]`

Ne change rien, sauf réparer une écriture coupée. Rend `branch`, `kind` (`forge` ou `roblox`), `files`, `objects`, `zones` et `classes` avec leur nombre, `undo`, `redo`, `problems` classés (`error`, `warning`, `note`) et `problems_total`, `cursor`. Avec `--since`, `lines` dit chaque événement en une ligne courte (`7 · mia · theme pirate · 37 fichiers`), `since` contient les événements d'après ce curseur (`--full` : tous les fichiers d'une commande large), `since_next` le curseur suivant s'il en reste, `outside` les fichiers changés par un autre programme.

### `query DOSSIER [filtres] [--sort CLÉ[:desc]] [--limit N] [--after PLUS] [--full]`

Ne change rien. Les filtres s'ajoutent.

| Filtre | Trouve |
| --- | --- |
| `--id ID` | cet objet ; dans un jeu reçu, un chemin va aussi |
| `--zone ZONE` | un fichier, son nom court, un cadre d'écran (`Bag/Side`), ou un chemin de la place (`Workspace/Map`) |
| `--depth N` | N niveaux sous la zone, 1 pour ses enfants ; la zone elle-même vient avec eux |
| `--class CLASSE` | cette classe. Une classe qu'aucun objet n'a lui-même (`BasePart`, `GuiObject`, `Light`) donne toutes celles d'en dessous. `Part+` : elle et celles d'en dessous. `Part\|Seat` : l'une ou l'autre |
| `--name MOT` | partie du nom, sans la casse |
| `--tag ÉTIQUETTE` | jeu reçu : étiquette de CollectionService |
| `--setting NOM` | le fichier écrit ce réglage |
| `--setting NOM=VALEUR` | aussi `!=`, `>`, `>=`, `<`, `<=`, et `~` (contient). `@NOM` : un attribut |
| `--uses RESSOURCE` | une valeur contient ce texte |
| `--near X Y Z RAYON` | près de ce point |
| `--where CONDITIONS` | tout cela ensemble, avec « ou », « sans » et des parenthèses |

```sh
build/studio query JEU --where 'class:BasePart (Transparency>0 | tag:Lave) !name:Test' --sort Size.Y:desc --limit 5
```

- Dans `--where` : `class:`, `name:`, `zone:`, `tag:`, `uses:`, `id:`, ou un réglage comparé. Deux conditions côte à côte : les deux. `|`, `or`, `ou` : l'une ou l'autre. `!`, `not`, `sans` : pas celle-ci. Une valeur avec des espaces se met entre guillemets : `Size="4 1 2"`.
- Une partie d'une valeur : `Size.Y`, `Color.R`, `Position.X.Offset` sur un écran.
- `Material=Neon` et `Color=#FF0000` marchent, même si la place garde des nombres.
- Dans un jeu reçu, un réglage que le fichier ne dit pas vaut celui que Roblox donne à cette classe. Un objet qui n'a pas ce réglage ne répond ni à `=` ni à `!=`.
- `--sort` : `name`, `class`, `path`, `distance` (avec `--near`), un réglage ou `@attribut`. Ce qui n'a pas de valeur vient en dernier.

20 objets par réponse, 1000 au plus. `total` compte tout. Si `more` n'est pas nul, le donner à `--after` avec la même demande ; il ne vaut que pour sa révision. `asked` montre les valeurs dont la demande parle. `--full` ajoute toutes les propriétés, `tags` et `attributes` ; `--id` aussi.

**Une demande fausse n'est jamais « rien trouvé ».** Elle est refusée (code 2), et `near` donne les trois noms les plus proches :

| `finding` | Sens |
| --- | --- |
| `UNKNOWN_ZONE`, `UNKNOWN_CLASS`, `UNKNOWN_PROPERTY` | personne ne s'appelle ainsi, ni dans ce jeu, ni dans Roblox |
| `UNKNOWN_TAG`, `UNKNOWN_ATTRIBUTE` | aucun objet de ce jeu ne l'a |
| `UNKNOWN_VALUE` | ce réglage ne vaut jamais cela (`Material=Neonn`, `Anchored=yes`) |
| `NOT_FOUND` | `--id` : aucun objet |
| `BAD_REQUEST` | la phrase dit quel mot n'est pas compris |

`NOTHING_FOUND` veut donc dire : compris, et aucun objet. Pour un `--name` sans réponse, `near` propose trois noms. `notes` dit quand un réglage existe et qu'aucun des objets regardés ne l'a.

### `change DOSSIER [--at RÉVISION] [--strict] [--write] [--by NOM] [--key CLÉ] [--drag GESTE] OPÉRATION`

Sans `--write`, montre ce qui changerait. Avec `--write --at RÉVISION`, tout est écrit ou rien. `changes` donne pour chaque objet `before` et `after` (20 au plus, `total` les compte).

| Opération | Effet |
| --- | --- |
| `move ID DX DY DZ` | déplace |
| `rotate ID DEGRÉS` | tourne autour de la verticale ; sur un écran, change `Rotation` |
| `repeat ID FOIS DX DY DZ` | ajoute autant de copies, chacune un pas plus loin ; 1000 au plus par objet |
| `put ID X Y Z` | pose à cet endroit |
| `rename ID NOM` | change le nom, garde l'id |
| `set ID PROPRIÉTÉ VALEUR` | change un réglage, parmi ceux que `query --id` montre |
| `copy ID [DX DY DZ]` | copie, avec un nouvel id |
| `remove ID`, `delete ID` | supprime |
| `add FICHIER CLASSE NOM X Y Z L H P` | ajoute `Part`, `SpawnLocation` ou `Seat` dans une carte `.scene` |
| `add FICHIER Model NOM X Y Z [QUARTS, ou RX RY RZ]` | pose un modèle dans un `.place` |
| `add PARENT CLASSE NOM [X Y Z [L H P]]` | jeu reçu : ajoute un objet, sauf un script |
| `edit FICHIER AVANT APRÈS` | remplace des mots d’un texte du jeu, script et fiche compris ; `AVANT` doit y être une seule fois |
| `create FICHIER TEXTE`, `remove FICHIER` | un fichier entier de `code/`, `maps/`, `ui/`… arrive ou s’en va |
| `add FICHIER PIECE NOM X Y Z [QUARTS, ou RX RY RZ]` | pose une pièce dans une carte `.pieces` |
| `text FICHIER EMPREINTE TEXTE` | pour les outils : un fichier entier, si son SHA-256 est encore EMPREINTE ; `-` : pas de fichier, avant ou après |
| `into ID PARENT` | jeu reçu : change de parent ; `PARENT` est un id ou un chemin |

Dans une carte avec `arc` ou `ahead`, un bloc qu'aucune piste ne continue change seul, à l'octet près. Un bloc d'une piste, ou celui dont elle part, déplie cette piste en un `add` par bloc : les commentaires et les autres pistes restent, et `notes` le dit. Un fichier avec `select`, `delete`, `undo` ou `redo` est récrit en entier, et c'est dit aussi.

Sur un écran, `move ID DX DY` compte en pixels. Dans un jeu reçu, déplacer un modèle déplace ses blocs. `notes` dit ce qu'il faut savoir : fichier venu d'une fiche, script qui garde l'ancien nom, valeur qui n'a pas pu être copiée.

`edit`, `create` et `remove` se passent de `--at` : les mots disent où écrire, et ce que d’autres ont écrit autour reste. Ils sont dans le journal, donc `undo --by` les rend, et les révisions lues par les autres restent connues. Un `edit` dont les mots n’y sont plus est un `CONFLICT` qui dit qui est passé. Ce qui suit `edit FICHIER` est du texte, même `--ceci`. Un `.ui`, un `.scene` ou des réglages illisibles sont refusés ; un script ne l’est pas : le dire est le travail de `studio check`.

Plusieurs objets d'un seul geste : `move ID,ID,ID 3 0 0`, de même pour `copy`, `delete`, `set`, `rename`, `into`. Un objet contenu dans un autre de la liste ne bouge pas deux fois. `put` n'en prend qu'un.

`select` donne les objets à choisir ensuite : ceux qui ont changé, les copies après `copy`, rien après `delete`. Après `undo`, ceux que la demande nommait : annuler une suppression rend la sélection.

Plusieurs opérations en une fois, toutes ou aucune, un seul `undo` : `--do "move ID 3 0 0" --do "delete ID"`, ou `--from FICHIER` (`-` pour l'entrée), une par ligne. Une valeur avec des espaces se met entre guillemets dans une ligne.

- `--by` : qui change. Le journal le garde, et `undo --by` s'en sert.
- `--key` : à donner par un programme qui peut perdre la réponse. La même demande avec la même clé n'agit qu'une fois.
- `--drag` : les changements qui se suivent avec le même geste s'annulent en une fois. Si un autre écrit au milieu, le geste s'annule en deux fois.
- Un conflit ne perd rien : relire, puis redemander à la nouvelle révision.

Annuler : `undo`.

### `undo DOSSIER [--under] [--by NOM] [--at RÉVISION] [--key CLÉ]` et `redo`

Écrit tout de suite. Annule aussi bien `theme`, `add` ou `game` qu'un `change`. Sans `--by`, annule la dernière commande, de qui que ce soit. Avec `--by NOM`, le dernier de NOM, sous ceux des autres, qui restent. Marche après fermeture. 1000 changements au plus.

- Rend les octets d'avant quand le fichier n'a pas changé depuis, ou quand les lignes ou les mots se séparent. Un objet supprimé revient après celui qu'il suivait. Si plusieurs voisins ont été supprimés par des personnes différentes, l'ordre des lignes peut changer, pas les objets.
- `CONFLICT` si la même chose a changé après : `Position of Wall (o…) was changed by bob at event 2`. Une fois ce changement annulé, l'autre peut l'être.
- `CONFLICT` si un autre programme a changé le même fichier depuis.
- `--at` est strict sans `--by`. Avec `--by`, il est accepté si NOM n'a rien fait depuis, et si personne n'a annulé un de ses changements.
- `NOT_LAST` si la dernière chose faite vient d'un éditeur, d'une main ou de Git. Sans cela, `undo` rendrait le changement d'avant, pas celui qu'on croit. La réponse nomme les fichiers et ce qu'elle aurait annulé ; `--under` le fait quand même. Avec `--by NOM`, c'est déjà dit : le sien, sous le reste.
- Un changement de NOM efface ce que NOM pouvait refaire, pas ce que les autres pouvaient refaire.

## Fichiers

- `studio.ids`, à versionner : les identités.
- `.studio/seen/` : ce que disaient les écrans à la dernière lecture, cru seulement pour les mêmes octets et le même programme. Se supprime sans rien perdre.
- `.studio/`, local, ignoré par Git : le journal de toutes les commandes, `studio/journal/README.md`. Le supprimer perd l'historique, pas le jeu.
- Une commande de `change`, `undo` ou `redo` tuée pendant l'écriture est annulée ou finie par la suivante, quelle qu'elle soit, même `state` ou `query` : elle avait noté chaque texte avant d'écrire. La réponse a alors `repaired` : `TAKEN_BACK` (le jeu est comme avant) ou `FINISHED` (le changement est entier). Un `undo` qui suit une telle coupure rend l'état d'avant elle, et rien de plus.
- Une autre commande (`game`, `theme`, `add`…) arrêtée au milieu, par Ctrl-C ou une panne, n'efface jamais rien : personne ne sait dire quels fichiers viennent d'elle et lesquels ont été écrits à la main ensuite. La commande suivante le dit (`STOPPED`), avec les fichiers changés depuis son début, les derniers écrits d'abord, et tout reste. `studio undo` montre cette liste et ne rend rien ; `studio undo JEU --arret` les rend tous comme avant. Dans la fenêtre : Annuler montre la liste, Annuler encore une fois les rend.

## Taille des réponses

Octets, mesurés sur la ligne de commande :

| | RoyaumeMine | Jeu reçu de 50 011 objets |
| --- | --- | --- |
| tous les objets, page après page | 75 029 | 5 835 010 |
| `state` | 919 | 1 074 |
| `query` sans filtre, 20 objets | 2 877 | 2 383 |
| `query` avec zone et nom | 1 397 | 394 |
| `query --near` | 717 | 379 |
| temps d'un `query` | 10 ms | 0,2 à 0,45 s |

À dix dans un jeu de 806 objets, un changement chacun toutes les demi-secondes : 24 ms, 54 ms pour 95 sur 100 ; seul, 14 ms. Un changement se prépare pendant que les autres écrivent, et n’attend que pour écrire ; lire n’arrête personne. L’essai : `tests/ensemble`.

Dans un jeu de 50 001 objets, `change --write` prend 0,4 s à la révision du moment, 0,8 s à une plus vieille ; `undo --by` sous le travail des autres, 1,2 s. Une seule commande écrit à la fois, `theme` et `game` compris : au-delà de 45 secondes d'attente, `BUSY`.

## Limites

- `state` demande ses problèmes à `studio check`, lancé à côté. S'il manque, `CHECK_MISSING` le dit.
- Un changement fait par l'éditeur ou à la main est noté à la commande suivante, comme « un autre programme ». Il n'est jamais écrasé : `undo` s'arrête devant (`NOT_LAST`, `CONFLICT`).
- Écrire plusieurs fichiers n'est d'un seul coup que pour les programmes qui passent par ici : un autre, qui lit au même moment sans le verrou, peut voir un fichier déjà changé et l'autre pas encore.
- Les éléments dans un `repeat` ou une `piece` changent partout où ils servent.
- `--by` est un nom donné, pas une preuve d'identité.
- Dans un jeu reçu de Roblox, annuler une suppression sous le travail des autres peut être refusé quand des objets de même nom ont aussi été copiés ou supprimés : les lignes de `changes/` désignent un objet par son chemin. Rien n'est écrit ni perdu. Sur 600 parties au hasard faites pour se gêner, 4 finissent ainsi, aucune avec un faux résultat.
- Un journal d'avant `--by` se lit encore. On ne remonte pas au milieu d'un de ses gestes : `CONFLICT`, comme avant.
- Une police d'un jeu reçu est son adresse : chercher `Font~Gotham`, pas `Font=Gotham`. Un attribut de type séquence n'est pas comparé.
- Sans `references/api.txt` à côté de `build/`, seules les classes et les propriétés du jeu sont connues ; `UNKNOWN_CLASS` le dit.
- Le journal garde 64 Mio par jeu. Au-delà, les plus vieux événements sont oubliés, et `state` le dit.

## Preuves

`blood test ops`, depuis `studio/`, avec `build/studio` et `build/bloodstudio-ops` à jour :

- `first_tests.blood` : un minerai de RoyaumeMine bouge de 3 studs, revient, repart ; la place construite, relue par `rbxlx`, n'a que ce changement ; les parties passent encore.
- `size_tests.blood` : même chose sur un jeu reçu de 50 001 objets ; après `undo`, la place est celle de départ, octet pour octet.
- `find_tests.blood` : chaque filtre, chaque demande fausse, sur un jeu reçu et un jeu écrit ici ; plusieurs objets déplacés, copiés, supprimés et rendus avec leur sélection ; une transaction refusée à sa quatrième opération n'écrit rien.
- `safe_tests.blood` : sept changements aller et retour, gestes, clés, seize programmes à la fois, commandes tuées, fichiers changés par un autre, et le même avis que `studio check` sur ce qui casse un jeu.
- `screen_tests.blood` : chaque élément de chaque écran des kits change seul.
- `together_tests.blood` : dix programmes font cent changements lus à la même révision, sans un refus, et le jeu est octet pour octet celui de cent changements l'un après l'autre ; les dix annulent les leurs en même temps, et le départ revient. Deux sur une même propriété : un gagne, l'autre est refusé. Et trois personnes au hasard, sur de vieilles révisions, sur un jeu écrit ici et un jeu reçu.
- `fiche_tests.blood` : sept noms changés dans des jeux faits par une fiche ; la fiche change ensuite, et le jeu suit, sans retouche inventée. `undo` puis `redo` rendent les mêmes octets, `studio.made` compris.
- `whole_tests.blood` : vingt changements sur un jeu en Blood, quinze sur le même reçu de Roblox en Luau, et vingt l'un sur l'autre sur un jeu de tous les kits. Les parties d'avant passent après ; chaque annulation rend les mêmes octets. Une fiche renommée quatre fois refait le même jeu, et un joueur d'avant garde son argent et sa pioche. Cinq personnes écrivent dans le même script depuis la même révision.
- `choose_tests.blood` : neuf gestes de groupe, chacun un seul `undo` aux mêmes octets ; les noms ; la révision prise seule ; quatre programmes en même temps, sur la même couleur (un passe, trois sont prévenus) puis chacun sur son objet (rien de perdu) ; les mêmes choix dans un jeu reçu.
- `mass_tests.blood` : dix-neuf gestes de groupe dans des pièces, un écran et des pistes, comparés au même fait objet par objet.
- `arrange_tests.blood` : dix gestes au sol, alignés, répartis, remplacés, chacun un seul `undo` ; les mêmes dans un jeu reçu, que `studio build` construit.
- `village_tests.blood` : un jeu reçu plein de noms en double, de modèles dans des modèles, de blocs sans nom, d'étiquettes et d'attributs : trente gestes de groupe, chacun annulé et refait, les fichiers comparés octet pour octet ; la place gardée, prise seulement quand elle est la bonne.
- `readers_tests.blood` : 52 lignes de Luau qui disent chacune si « Lave » est un nom ou un texte : aucun nom pris, aucun texte oublié.
- `phrase_tests.blood` : un texte changé dans trois sortes de fichiers, chacun avec ses guillemets ; le mot du programme et le nom de l'écran restent.
- `choose.blood` : un groupe écrit d'un coup est le même texte qu'un objet après l'autre.
- `words_tests.blood` : trois personnes dans un même script, chacune rend ses mots ; son propre travail ne refuse personne ; un écran gardé n’est cru que pour les mêmes octets.
- `merge.blood` : deux textes venus du même se réunissent ou se refusent.
