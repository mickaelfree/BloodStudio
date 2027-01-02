# Jouer dans la fenêtre : le contrat

Aujourd'hui, `live.blood` rejoue la partie depuis le début toutes les 0,5 s. C'est trop lent pour un vrai jeu (Pet Blitz : 1,7 s de chargement, 17 000 objets). Le jeu doit être chargé **une fois** dans un processus qui reste ouvert.

## Le processus

`bloodstudio-luau --live [--game]`, avec les limites de `--game` pour la mémoire, et un temps de calcul limité **par pas**. L'éditeur l'arrête quand la partie s'arrête ou que la fenêtre se ferme. Il ne bloque jamais la fenêtre.

Entrée : `program N\n` puis N octets de Luau, ensuite des ordres, un par ligne, champs séparés par une tabulation, texte échappé avec `\t \n \\` :

| Ordre | Effet |
| --- | --- |
| `screen LARGEUR HAUTEUR` | Taille de la vue 3D, en pixels. |
| `join NOM X Y Z` | Un joueur arrive. |
| `at NOM X Y Z` | Où la fenêtre a déplacé son personnage. |
| `touch NOM ID` / `leave NOM ID` | Contact avec un bloc. |
| `click NOM ID` | Clic sur un élément d'interface. `down` ou `up` après l'ID : une moitié seulement, pour un bouton que l'on tient. |
| `wheel NOM ID CRANS` | Molette sur une liste. |
| `mouse NOM X Y [ID]` | Le pointeur bouge : place dans l'image, et bouton d'un écran du monde sous lui. Donne `MouseEnter`, `MouseLeave`, `MouseMoved`, `GetMouseLocation`. Sans place : il a quitté l'image. |
| `canvas ID L H` | Cet écran du décor est vu à cette taille ; `0 0` : on ne le voit plus. |
| `key NOM TOUCHE down/up` | Clavier. |
| `go NOM X Y Z` | Le joueur va là, comme dans une partie écrite. Le `at` de la fenêtre qui arrive au même pas est oublié : il est plus ancien. |
| `give NOM CASH N` | De l'argent ou un score, comme `give` dans une partie écrite. |
| `say NOM MOTS` | Le joueur écrit ces mots. |
| `set FICHIER:CLÉ VALEUR [watch]` | Une valeur d'un module change tout de suite, pour le serveur et chaque joueur, sans toucher au fichier. CLÉ est sa place : `Rock.Gain`, `Zones[Cave].Price`, `Days[2]`. Nombre, `true`/`false`, texte, ou couleur `#RRVVBB`. |
| `past` ; `past stores` | Ce que les joueurs ont et l'heure ; ce que le jeu a sauvegardé. La réponse est faite d'ordres pour la partie suivante. |
| `clock S` ; `store ID CLÉ JSON` ; `set …` | Avant le premier `step` : l'heure, les sauvegardes et les réglages que les scripts trouvent en démarrant. |
| `before date 2027-01-02 10:05` | Avant le premier `step` : une ligne de départ d’une partie écrite, que les scripts trouvent en démarrant. |
| `rest NOM QUOI VALEUR` | Rend un score ou la vie d'avant. `past lost NOM QUOI AVANT MAINTENANT` dit ce qui n'a pas pu l'être. |
| `trace` ; `trace sons` | Avant le premier `step` : dire aussi ce que chaque joueur perçoit, caméra et sons. Sans cet ordre, rien n'en est calculé. `sons` : un jeu sans le kit `sons` est quand même entendu (`mute`). |
| `step SECONDES` | Avance le temps, puis répond. |

Réponse à chaque `step`, seulement ce qui a changé, terminée par une ligne `.` :

| Ligne | Sens |
| --- | --- |
| `part ID X Y Z LX LY LZ R G B YAW TRANSPARENCE SOLIDE TANGAGE ROULIS` | Bloc nouveau ou modifié. |
| `part … VX VY VZ RX RY RZ` | Six champs de plus pour un bloc ancré qui a une vitesse, puis une rotation en radians par seconde. |
| `tuned FICHIER:CLÉ ÉTAT VALEUR` | Réponse à `set`. `set` : les scripts qui la lisent à partir de maintenant l'ont ; `later` : aucun script n'a encore lu ce fichier ; `read`, avec `watch` : un script vient de la lire. Sans `read`, un script a pu recopier l'ancienne au départ : il faut redémarrer. |
| `soil X Y Z SX SY SZ SUITE` | Des cubes du sol lisse ont changé : coin bas et taille, en cubes de 4 studs, puis `NOMBRExCUBE` séparés par des virgules, X d'abord, puis Z, puis Y. CUBE = matière + plénitude × 256 + eau × 65536. |
| `soil clear` | Il n'y a plus de sol. |
| `soil ink N:RRVVBB,…` | Les couleurs qu'un script a données à des matières du sol (numéro, puis couleur) ; les autres gardent celle de la place. |
| `copy DE ID` | Avant le premier `part` d'un bloc cloné par un script : même forme et mêmes images que DE. |
| `form ID N` | Forme d'un bloc créé par un script, ou changée par lui : numéro de `PartType` (0 boule, 1 bloc, 2 cylindre, 3 coin, 4 angle). Un bloc n'est pas dit. |
| `gone ID` | Bloc ou élément d'interface disparu ou caché. |
| `at NOM X Y Z` | Un script a déplacé le personnage. |
| `walk NOM VITESSE SAUT LIBRE` | Comment la fenêtre peut déplacer ce personnage. LIBRE vaut 0 s'il est mort, ancré ou assis. |
| `throw NOM VX VY VZ` | Un script lance ce personnage, ou il sort d'un siège : la fenêtre lui donne cette vitesse, en studs par seconde. Elle n'est dite que pour un personnage qu'elle conduit (`at`). |
| `gui ID ORDRE X Y L H GENRE FOND_R FOND_G FOND_B FOND_T TEXTE_R TEXTE_G TEXTE_B TEXTE_T TAILLE ARRONDI CLIC TEXTE` | Élément visible du premier joueur, en pixels, déjà découpé et trié ; GENRE vaut `frame text button image field` ; CLIC vaut 0, 1, ou 2 pour une liste que la molette fait défiler. |
| `mark ID DESSUS R V B PART R V B PART PIECE…` / `unmark ID` | `Highlight` : voir `studio/render/README.md`. Une PIECE `@NOM` est tout le personnage de ce joueur, dessiné par la fenêtre. |
| `fx ID CLASSE PIECE NOM=VALEUR…` | Particules, `Beam`, `Trail`, `Fire`, `Smoke`, `Sparkles`, lampes : voir plus bas. `gone ID` l'enlève. |
| `emit ID N`, `clear ID`, `forward ID N`, `offset ID X` | `Emit`, `Clear`, `FastForward` et `SetTextureOffset`. |
| `fx ID CLASSE -1 NOM=VALEUR…` | `Lighting` et ce qu'il contient, seulement après un premier changement par un script : tout le ciel est alors redit et remplace celui du fichier. |
| `look ID MATIERE REFLET [R V B]` | `Material` (numéro) et `Reflectance`, quand un script les donne. Les trois dernières cases, de 0 à 1 : la `Color` de la `SurfaceAppearance` de la pièce, seulement si un script l'a changée. |
| `limb ID NOM X Y Z LX LY LZ` / `unlimb ID` | La pièce ID du personnage NOM porte quelque chose à montrer. Sa place depuis le `HumanoidRootPart`. |
| `board` `unboard` `bsize` `bgui` `bgone` | Écrans du décor, décrits en tête de `studio/sim/existing_gui.blood`. |
| `eye T NOM X Y Z HAUTEUR ANGLE ROULIS OUVERTURE COMMENT` | Après `trace` : la caméra de ce joueur, en degrés, quand elle change. COMMENT : `jeu`, un script la pose ; `tourne`, Roblox la pose autour du personnage, dans la direction donnée par un script ; `yeux`, première personne ; `libre`, le joueur la tourne, supposée derrière lui. |
| `sound T QUI N NOM NUMERO X Y Z VOLUME VITESSE BOUCLE PRES LOIN` | Après `trace` : un `Sound` part. QUI vaut `-` pour tous ; X vaut `-` quand il n'a pas de place. VOLUME compte ses `SoundGroup`. `loud T QUI N VOLUME X Y Z` : il change ; `hush T QUI N` : il finit. |
| `mute T QUI NOM X Y Z` | Après `trace` : le kit `sons` a été appelé pour ce nom, qui n'a pas encore de fichier. Silence dans Roblox. |
| `log NIVEAU TEXTE` | `info warn error`, avec le script et sa ligne. |
| `fail RAISON` | La partie s'arrête. |

ID est un entier stable pendant la partie. Ceux de l'interface commencent à 1000000000. La ligne `gui` peut avoir d'autres champs après TEXTE. Pour une image, TEXTE est vide : son numéro et sa découpe sont dans ces champs, décrits en tête de `studio/sim/existing_gui.blood`. Le fichier est lu par la fenêtre dans `$BLOODSTUDIO_ASSETS/ID`, sinon `~/.cache/blood-studio/assets/ID`. Pas de hasard ni d'horloge réelle : les mêmes ordres donnent les mêmes réponses. `studio play` ne change pas et reste la preuve automatique.

### Effets

- Au début, le jeu dit tous les effets visibles, ceux du fichier aussi. Ensuite seulement ce qui change, une fois par `step`. Un effet éteint depuis le début n'est pas dit.
- `At=` : la place de l'`Attachment` dans la pièce, 12 nombres comme un `CFrame` de `docs/ROBLOX.md`. Absent : l'effet est dans la pièce même. Un `Beam` ou un `Trail` a deux bouts : `Part0= At0= Part1= At1=`. `Anchored=true` : la pièce est ancrée.
- NOM et VALEUR suivent `docs/ROBLOX.md`. Une propriété absente a la valeur d'un fichier qui ne la dit pas.
- Redire un effet ne fait pas disparaître les particules déjà en vol.
- Les lignes sont faites par `studio/sim/existing_effects.blood`. Essai : `tests/studio_effects.sh [DOSSIER]`.

## Partage

- **play-moteur** : le processus, les ordres, `part gone at log fail`, la boucle de l'éditeur, le lancement sur un jeu neuf **et** un jeu existant (`base/`).
- **play-interface** : les lignes `gui` (calcul des positions dans le simulateur, fonction `__gui()` d'un nouveau fichier `studio/sim/existing_gui.blood`), leur dessin par-dessus la vue 3D et les clics.
- **editeur-blood** : écrire et convertir les scripts en Blood depuis la fenêtre.

## Plusieurs serveurs

`sim.several` fait d'un programme `--live` celui d'une partie à plusieurs serveurs. Mêmes ordres, même `step` ; en plus :

| Ligne | Sens |
| --- | --- |
| `server N` | les lignes qui suivent viennent du serveur N |
| `born T LIEU TRAVAIL RESERVE` | ce serveur naît |
| `where T NOM N` | ce joueur est dans le serveur N ; 0 : entre deux |

Un ordre va à tous les serveurs, et à ceux qui naîtront ; `at N ORDRE…` à un seul. Seul `studio replay` s'en sert, pas la fenêtre.
