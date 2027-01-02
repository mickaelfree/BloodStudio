# replay : revoir une partie, et comparer deux versions

```sh
bash tools/build-tools.sh replay render_cli clip      # render_cli pour les images, clip pour les films

studio replay JEU PARTIE                              # enregistre play/PARTIE.play et fait la page
studio replay JEU PARTIE --at 12.5 [--who Mia]        # l'état à cet instant, et l'image : joue jusque-là, sans rien garder
studio replay JEU PARTIE --at 0,4,12.5                # plusieurs instants d'un seul coup : chacun est celui demandé seul
studio replay JEU PARTIE --at 12.5 --sees Coffre,Mia  # chaque chose : vue, cachée par quoi, ou hors du cadre
studio replay JEU PARTIE --planche [N]                # la partie en une image, N instants, ou ceux de --at 0,4,12.5 ; avec --change ou --with : avant et après
studio replay JEU PARTIE --at 8 --appareil encoche    # la même partie sur ce téléphone ; aussi avec --planche, --change, --with
studio replay JEU PARTIE --who Mia                    # toute l'histoire d'un joueur
studio replay JEU PARTIE --object Rock3               # toute l'histoire d'un objet, avec ce qui l'a changé
studio replay JEU PARTIE --object Rocher1             # le nom que la partie emploie, même donné par un script
studio replay JEU PARTIE --change code/shared/BoutiqueSettings.blood:Torche.Price=75 [--film]
studio replay JEU PARTIE --with AUTRE_DOSSIER [--film]
studio replay JEU PARTIE --reduce [TEXTE]             # la plus courte partie qui échoue pour la même raison
studio replay FICHIER.replay --at 12.5                # sans le jeu : même après l'avoir changé
```

| En plus | |
| --- | --- |
| `--json` | pour un programme ; `at` en secondes, `cause`, `evidence` |
| `--all` | toutes les lignes, et les détails (places, couleurs) |
| `--images N` | 10 à 60 instants gardés par seconde, et la place à côté : pour la fenêtre (`studio desk`, Revoir une partie), qui va en avant et en arrière |
| `--server N` | une partie à plusieurs serveurs : celui-là, et non celui où est le joueur |
| `--camera X,Y,Z,ANGLE,HAUTEUR` | sinon l'œil du joueur quand un script le mène, et derrière lui, du côté dégagé, quand il le tourne lui-même |
| `--seed N` | fait commencer les tirages du jeu plus loin : une autre partie, toujours la même pour ce N. 0 : celle de `studio play` |
| `--no-image`, `--to DOSSIER` | sans image ; où écrire |

Codes : 0, ou 2 si la partie rate quelque chose ou si la demande est refusée (`{"ok":false,"error":"…"}`).

**`--at` ne note pas toute la partie.** Il joue jusqu'à l'instant demandé et lit tout à ce moment : même réponse que par l'enregistrement, qui sert s'il existe et si le jeu n'a pas changé. Sur `Ile` de DernierPhare, 113 s et 2 600 pièces, quatre cœurs : `--at 4` passe de 29 s et 118 Mo à 2 s et 0,9 Mo ; `--at 55` prend 5 s. Le temps partait dans la note de chaque changement et de sa cause, trois quarts du total.

**Une image déjà dessinée n'est pas refaite.** `build/garde/vues` du jeu garde les images de `--at` et des planches, sous l'empreinte de tout ce qui les fait : le programme qui dessine, la place, les lignes jusqu'à cet instant, l'œil du joueur, ce que demande `--sees`, les images reçues de Roblox. Un script changé ne refait que les instants qu'il touche. 72 images au plus ; une image abîmée est refaite ; `STUDIO_GARDE=0` refait tout et ne garde rien. Les films n'y mettent rien.

**Une planche ne note rien.** Chaque instant est une partie qui s'arrête là ; elles sont jouées ensemble, et trois images se dessinent à la fois. Chaque case est donc l'image de `--at` au même instant, en plus petit. L'enregistrement est fait à côté, sauf s'il est déjà là pour ce jeu et cette partie ; `--rapide` s'en passe, et c'est ce que fait `studio mcp planche`.

**Particules et traînées.** Elles viennent des secondes d'avant : `--at` et les planches rejouent pour le dessin le temps que vit la plus longue (20 s au plus), trente pas par seconde, avec les `Emit` des scripts, comme le film. Sans effet dans le jeu, rien n'est rejoué. La réponse dit ce qu'il y en a : `Dans l'image : 60 particules autour de 0.3 52.0 0.0, jusqu'à 4 studs ; 14.4 studs de traînée`, et avec `--json`, `effects`. `studio film --still` dit la même chose de la même façon : une épreuve (`film_tests`) compare les deux sur neuf cas, à deux grains et un demi-stud près ; la traînée suit les pas de la partie, un dixième de seconde.

Quatre cœurs ; « grand sol » est un jeu posé sur 4 096 studs de sol et de mer (15,8 millions de cubes), « jeu naval » `FlotteDesIles.fiche`, 2 689 objets, 21 s de jeu :

| | avant | première fois | ensuite |
| --- | --- | --- | --- |
| `--at 3`, grand sol | 4,3 s | 1,9 s | 1,0 s |
| `studio mcp planche`, grand sol, 13 s de jeu | 24 à 27 s | 4,6 à 5,9 s | 1,8 à 2,1 s |
| `studio mcp planche`, jeu naval | 10 s | 4,3 à 6,2 s | 3,8 à 5,0 s |
| `--planche`, jeu naval, avec l'enregistrement | 9,3 s | 11,1 s | 3,6 s |
| mémoire d'un dessin, grand sol | 1,9 Go | 0,7 Go | |

L'image montre ce que le jeu met aux joueurs, et les éléments d'écran tournés par `Rotation`.

Le jeu n'est jamais modifié : tout va dans `JEU/build/replay/PARTIE/`, et `--change` travaille sur une copie.

## Ce qui est dit

```
$ studio replay RoyaumeMine Boutique --change code/shared/BoutiqueSettings.blood:PiocheEnFer.Price=75
Premier instant différent : 1 s  message à l'écran  Ana · Boutique.Panel.Rows.PiocheEnFer.Buy : 150 → 75 …
Première différence qui compte : 6.5 s  contrôle  text Boutique.Panel.Rows.PiocheEnFer.Buy = 150 (found 75) : réussi → raté
  9 s  monnaie ou score  Ana · Or : 0 → 75 ; à la fin 5 → 80   ← click Ana Boutique.Panel.Rows.PiocheEnFer.Buy < code/server/Monnaie.blood (Luau 72) < …
Mesures, A puis B
  Ana · Or, reçu puis dépensé : 485 / 530 | 485 / 455  *
```

- **Une cause** se lit de gauche à droite : l'action de la partie, puis la ligne qui a écrit, puis celles qui l'ont appelée. Sans action : le script a agi plus tard, de lui-même. `(Luau 72)` est une ligne du Luau produit, pas du `.blood`. `?` : le changement n'a été vu que par une photo.
- **`--change FICHIER:CLÉ=VALEUR`.** Une clé à plusieurs endroits est refusée, avec la liste : `PiocheEnFer.Price (150), PiocheDOr.Price (5)…`. Pour changer un comportement, copier le jeu, modifier la copie, puis `--with`.
- **`--object NOM`** accepte tout nom porté pendant la partie, et le chemin qu'il avait à un instant (`Workspace/Carriere/Rocher1/Bloc_1`). Un objet qui a changé de nom dit quand : `Workspace/Carriere/Rocher, appelé « Rocher1 » de 0 s à la fin`. Le chemin du début est celui de l'objet, toute la partie. Si plusieurs objets ont porté ce nom et que l'un d'eux en a changé, la réponse est une question, avec les heures : `quel objet ? 2 ont porté le nom « Coin1 » : Workspace/Coin1 de 0 à 3 s, puis « Vieille » ; Workspace/Coin2 de 5 s à la fin`. Avec `--json` : `called`, et `others` pour ceux qui ont eu le même nom.
- **`voit autrement que le serveur`** : ce que l'ordinateur de ce joueur a de différent, hors de son écran.
- **`--reduce`** garde la même raison : mêmes mots, même valeur trouvée, et aucun autre problème en plus. `TEXTE` choisit le problème. Le résultat est une vraie partie, à copier dans `play/`.

## Ce que le joueur perçoit

La partie garde la caméra de chaque joueur, chaque son et le chemin de chaque corps (`sense.blood`).

```
  caméra : celle de Roblox, tournée par un script, en -135 4.62 32, hauteur 3.7°, angle 0°, ouverture 70°
  entend : armes_tir (force 0.7), explosion_eclat : demandé à 14.467 s, sans fichier, muet dans Roblox
```

- **Caméra** : `posée par un script` ; `celle de Roblox, tournée par un script` (première personne, recul, secousse) ; `celle de Roblox, que le joueur tourne` : supposée derrière lui. Notée à la dernière image de chaque pas. Une secousse reprise avant l'image suivante est vue quand même.
- **Sons** : nom, fichier, place, force à l'oreille, et la ligne qui les a demandés. Un nom du kit `sons` sans numéro est dit « sans fichier ».
- **Chemin** : `marche 12 studs` ou `est posé 30 studs plus loin, d'un coup` (`touch`, `go`, une porte). Dans `--who`, avec les sons.
- **Comparer** : « Ana · caméra, au plus 0 studs et 39.56° d'écart, à 13.2 s », et le premier son qui n'est pas le même. Chaque moitié de l'image est vue par l'œil de sa version.
- **Un monde dessiné par un script** (`studio niveau`) se voit, avec sa caméra.

- **`--sees NOM,NOM`** dessine la chose seule, puis compte ses points dans l'image entière : `vue à 40 %, derrière Carte/Mur`, `cachée, derrière Arena/Earth`, `hors du cadre, à gauche`, `mais minuscule : 12 points`. Un nom porté par plusieurs choses les dit toutes, 24 au plus. Ce que les boutons de l'écran recouvrent n'est pas compté.
- **`--planche`** avec un changement choisit les instants où les deux versions diffèrent, les plus importants d'abord, et écrit au-dessus ce qui a changé.

## Sur un téléphone

`--appareil petit|encoche|tablette|pc|tele|texte` : les appareils de `studio ux`, aux mêmes tailles. La partie est **rejouée** sur cet écran : le jeu lit `PreferredInput`, `TouchEnabled` et la taille de l'écran dès son arrivée, et se range comme il le ferait. L'image montre le téléphone entier : l'encoche, les deux boutons de Roblox en haut, son joystick et son saut, sauf si le jeu a mis `TouchControlsEnabled` à faux ; la réponse le dit. Les fichiers portent le nom de l'appareil (`a-8-encoche.png`, `planche-petit.png`).

Sans `--appareil`, une partie qui écrit `finger Mia screen 844 390` donne sa taille à l'image ; avec, l'appareil gagne. Un seul écran par partie, le même pour tous les joueurs. Refusé avec un fichier `.replay`, `--reduce`, `--film` et `--images`.

Les dégradés (`UIGradient` : couleurs, transparences, tour, décalage) et les polices à caractère sont dessinés, ici et dans `studio film` : LuckiestGuy, FredokaOne, Bangers, PermanentMarker, Sarpanch, GrenzeGotisch, Fondamento et Merriweather par leur propre dessin ; Cartoon, DenkOne, Creepster, SciFi, Michroma, Antique, Fantasy, Kalam, IndieFlower, PatrickHand, Bodoni, Garamond par la plus proche (`studio/ui/fonts/README.md`, licences écrites). Les autres gardent Inter. Un dégradé posé sur un `UIStroke` n'est pas dessiné. Le simulateur mesure toujours avec Inter : un `TextScaled` est réduit s'il déborde, `TextBounds` reste approché.

Ce que cela coûte, sur quatre cœurs : CoinRush 0,18 s avant et après ; `Ile` de DernierPhare 29,1 puis 29,5 s ; moins de 1 ko par partie quand la caméra ne bouge pas. Un enregistrement d'avant se relit, sans ces lignes.

## La page

`PARTIE.html` s'ouvre seule, sans réseau : la carte vue de haut, l'écran du premier joueur, la ligne de temps. « Lire » s'arrête au premier problème. Un clic sur un joueur ou un objet montre son état et son histoire ; un clic dans l'histoire va à cet instant. Flèches : action d'avant, action d'après.

`ab/ab.html` : les deux versions, même caméra, même instant, leurs différences et leurs mesures. `ab/b.html` est la page de la deuxième.

## Comment

| Fichier | Rôle |
| --- | --- |
| `watch.blood` | la sonde, greffée à la partie ouverte (`docs/PLAY.md`) : elle note, n'écrit rien dans le jeu |
| `live.blood`, `take.blood` | jouer et enregistrer ; le fichier `.replay` ; retrouver un instant |
| `state.blood`, `look.blood` | l'état du serveur et de chaque joueur ; ce qu'on en dit, les histoires |
| `reel.blood` | aller à un instant, dans les deux sens, en ne disant que ce qui change |
| `places.blood` | plusieurs serveurs : où est chacun |
| `sense.blood` | la caméra, les sons, le chemin |
| `names.blood` | les noms de chaque objet, et leurs heures |
| `edit.blood`, `compare.blood` | changer une valeur ; deux parties côte à côte |
| `reduce.blood` | la plus courte partie |
| `picture.blood`, `page.blood` | images et films ; pages |
| `garde.blood`, `past.blood` | les images déjà dessinées ; les particules et les traînées d'une image |
| `instants.blood` | `--at`, pour un instant ou plusieurs |
| `glass.blood` | sur quel écran : l'appareil, son encoche, les commandes de Roblox |
| `sight.blood`, `board.blood` | ce qu'on voit d'une chose ; les planches |

- Les actions ont lieu aux mêmes instants que dans `studio play` : mêmes contrôles, mêmes réponses.
- **Un `.replay` est du texte**, une ligne par fait : `entree` (la partie), `graine`, `reponse` (sauvegarde, règles du pays, passes : ce que le simulateur a répondu), `objet`, `set same gone back bye` (les changements), `photo` toutes les 5 s, `action`, `console`, `controle`, `eye sound loud hush mute` (voir `docs/PLAY.md`), et `vue`, les lignes de la fenêtre. `same` : le joueur voit de nouveau comme le serveur.
- **Photos.** La première est entière, avant tout script. La deuxième dit ce qui a changé depuis, les autres ce qui diffère de la deuxième.
- **Preuve que rien n'est oublié.** À chaque photo, la sonde relit tout le jeu, pour le serveur et pour chaque joueur, et compte ce qu'aucun changement n'avait dit (`manques`). Au-delà de 5000 objets, seulement à 5 s et à la fin.
- L'image est faite par `bloodstudio-render_cli`, le film par `bloodstudio-clip`. Le personnage est une figure simple : Roblox met celui du joueur.

Repères, 4 cœurs : RoyaumeMine, 36 s de jeu, 1900 objets : 0,6 s et 1 Mo. 14 000 blocs dont 200 repeints chaque seconde, 55 s : 3,5 s et 14 Mo. Film de 36 s : 7 s.

## La page

`PARTIE.html` se regarde seule, sans rien à côté : la carte de haut, **le monde par l'œil du joueur** avec son écran par-dessus, et ce qu'il entend, à quelle distance et avec quelle force. En jaune sur la carte, ce que voit sa caméra ; en vert, chaque son là où il part ; en gris, un son demandé sans fichier. `‹` `›`, ou `,` et `.` : un pas en arrière, en avant. Ce monde est fait de blocs pleins : pas de formes, de matières ni d'ombres, que `--at` dessine. Rien n'y est joué à voix haute : la page n'a pas les fichiers des sons.

## Plusieurs serveurs

Une partie qui commence par `servers` (`studio/sim/README.md`) est jouée pour de vrai : chaque serveur est un enregistrement entier, dans le même fichier, avec les mêmes instants et les mêmes contrôles que `studio play`.

- La réponse dit chaque serveur, son lieu, quand il naît, et chaque voyage.
- `--at` et `--planche` suivent le joueur de `--who`, sinon le premier arrivé, d'un serveur à l'autre ; `--server N` en choisit un. Entre deux serveurs, `--at … --who` le dit.
- `--who` et `--object` racontent tous les serveurs, `[serveur 2]` devant chaque ligne.
- `--change` et `--with` comparent serveur par serveur, puis montrent celui qui change le plus.
- La page du serveur 2 est `PARTIE-2.html`.

Huit joueurs, trois serveurs, 66 s de jeu : 2,3 s. `studio film` refuse ces parties, en le disant.

## Limites

- `PlayOnRemove` n'est pas entendu, et la durée d'un son n'est pas connue : deux secondes.
- Une partie est simulée, avec les limites de `studio/sim/README.md`.
- `--who` montre l'écran et le monde de ce joueur, en rejouant pour lui. Un fichier `.replay`, le film et la page n'ont que ceux du premier.
- Les images d'un écran ne sont pas dessinées (leur place, en gris), ni les `BillboardGui` et `SurfaceGui`.
- Des membres d'un personnage, seuls sa place, sa vie et ses outils sont gardés.
- Un `ObjectValue` qui montre un objet caché à un joueur n'est vu qu'à la photo suivante.
- La page et les histoires montrent un objet sous son chemin du début, comme titre. Deux noms donnés dans le même pas (0,1 s) : seul le dernier est connu.
- `--object` ne connaît pas les noms avec des points (`Boutique.Panel.Open`) : les écrire avec `/`.
- Le joueur saute d'un objet à l'autre, comme dans `studio play` : pour le voir marcher, `studio film`.
- Deux versions qui créent leurs objets dans un autre ordre, avec le même nom, peuvent être appariées de travers : `Coin[2]` est le deuxième vu.

Preuves : `cd studio && blood test replay`, avec les vrais programmes, sur des copies.
