# desk : la fenêtre du studio, en Blood

```sh
bash tools/build-tools.sh desk ops vm plugin
build/studio desk games/Mine                    # la fenêtre
build/studio desk games/Mine --texte 150 --clair
build/bloodstudio-desk games/Mine --gestes GESTES.txt --image fenetre.png   # sans écran
```

La scène, la liste des objets, les réglages de l'objet choisi, l'historique, le jeu joué soi-même, ses scripts, ses outils ajoutés, et l'envoi. Un changement fait par une IA ou un autre programme apparaît en une demi-seconde environ, sans rien faire.

L'ancienne fenêtre (`studio/native`) reste en place tant que le tableau « Ancienne et nouvelle fenêtre » a des « non ».

## Gestes

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Choisir | toucher l'objet, ou sa ligne | Tab jusqu'à la liste, puis Haut et Bas |
| Déplacer (D) | tirer l'objet choisi ou une flèche X, Y, Z ; Maj : en hauteur | flèches, Page ; Maj : 5 studs |
| Tourner (T) | tirer l'objet à droite ou à gauche ; boutons Gauche, Droite | Gauche, Droite |
| Agrandir (G) | tirer une flèche : ce côté seul bouge | flèches, Page |
| Régler | toucher une valeur, l'écrire ; boutons − et + dessous | Tab, Entrée ; Haut et Bas changent un nombre |
| Caméra | tirer la scène ; bouton droit : glisser ; molette ; − + Cadrer | C cadrer, + et − ; Ctrl et flèches : tourner |
| Annuler, rétablir | boutons | Ctrl Z, Ctrl Y |
| Copier, supprimer | boutons | Ctrl D, Suppr |
| Jouer soi-même | bouton Jouer | J ou F5 |
| Faire défiler une liste ou les réglages | tirer, ou molette | Tab y va seul |
| Scripts du jeu | bouton Plus | S |
| Outils ajoutés, envoi, essais de `play/`, fond clair ou sombre | bouton Plus | dans le menu : Haut, Bas, Entrée ; E : les essais |
| Textes plus grands | | Ctrl + et Ctrl − |
| Abandonner | | Échap, même au milieu d'un geste |

Un pas vaut 0,5 stud ; en tirant avec Ctrl, 0,1. Un geste est une seule annulation ; les touches qui se suivent à moins de 0,7 seconde aussi.

### En jeu

Les vrais scripts tournent dans `bloodstudio-vm --live` (`docs/PLAY.md`) ; la fenêtre déplace le joueur et montre les écrans du jeu. Rien n'est écrit dans le jeu, et Arrêter rend la scène telle qu'elle était.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Marcher | bouton Manette : un rond à tirer | Z Q S D, W A S D, Haut, Bas |
| Sauter | bouton Manette : Sauter | Espace |
| Tourner la vue | tirer l'image, n'importe quel bouton | Gauche, Droite |
| Approcher, éloigner | molette | |
| Cliquer un bouton du jeu, un objet, un panneau du décor | toucher | |
| Faire défiler une liste du jeu | molette | |
| Ce que disent les scripts | bouton Console ; il compte les erreurs | |
| Pause | bouton | F6 |
| Arrêter | bouton | Échap ou F5 |

Les autres touches vont au jeu. Une erreur d'un script s'écrit en bas, avec son fichier.

### Les scripts

La liste montre les `.blood` et `.luau` de `code/` et de `src/`. Enregistrer vérifie le jeu : une faute marque sa ligne et dit pourquoi ; sinon le jeu rejoue seul, à droite du texte (bouton Rejoue seul pour ne plus le faire). Une erreur pendant la partie marque aussi sa ligne : celle du Blood, retrouvée depuis le Luau produit.

| Geste | Souris ou doigt | Clavier |
| --- | --- | --- |
| Enregistrer et rejouer | bouton | Ctrl S |
| Choisir du texte | tirer ; Maj : jusqu'ici | Maj et flèches, Ctrl A |
| Annuler, rétablir, dans ce script seulement | boutons | Ctrl Z, Ctrl Y |
| Couper, copier, coller, avec les autres programmes aussi | | Ctrl X, C, V |
| Décaler des lignes | | Tab, Maj Tab |
| Chercher | bouton | Ctrl F, puis Entrée |
| Écrire, ou jouer à côté | toucher le texte, ou le jeu | |
| Aller aux boutons, revenir à la scène | | Échap puis Tab ; Échap deux fois |

Si quelqu'un a changé le même script entre-temps, rien n'est écrit : on prend son texte ou on garde le sien, et l'autre reste à un Annuler. La fenêtre ne se ferme pas sans le dire sur un script qui n'est pas enregistré.

### Les outils ajoutés

Plus, puis Outils ajoutés : ceux de `studio plugin list` (`docs/PLUGINS.md`), avec ce qu'ils ont le droit de faire. Ce qui est demandé a déjà une valeur : la zone où l'on regarde, un modèle du jeu. Un même bouton fait le tour :

1. **Voir ce qu'il ferait** : l'outil travaille sur une copie du jeu, et la scène montre cette copie, ce qui change entouré. Rien n'est écrit.
2. **Écrire dans le jeu** : exactement ce qui était montré, en un seul changement.
3. **Annuler tout**. Si quelqu'un a changé le jeu depuis, rien n'est annulé, et c'est dit.

### L'envoi

Plus, puis Envoyer à Roblox : le jeu est construit, et la fenêtre dit ce qui partirait. Rien n'appelle Roblox avant que le numéro de la place soit écrit **une deuxième fois** ; il s'efface après chaque envoi. Par défaut, c'est un brouillon. La clé vient de `ROBLOX_API_KEY` ; elle n'est ni montrée, ni écrite. `studio push` fait l'envoi ; une version en ligne jamais vue ici n'est remplacée que si on le demande.

Jamais essayé sur le vrai Roblox : seulement sur le faux, `tests/cloud/witness`.

## Ancienne et nouvelle fenêtre

Geste par geste, les commandes qui marchent dans `studio/native` (celles qui y sont grisées ne comptent pas). Preuve : le test de `desk` qui le fait.

| Geste de l'ancienne | Ici | Preuve |
| --- | --- | --- |
| Choisir, déplacer, agrandir, tourner, pas d'aimant | oui | `the pointer moves, turns and resizes` |
| Dupliquer, supprimer, annuler, rétablir | oui | `gestures without sense…` |
| Cadrer, approcher, remettre la vue | oui | `everything can be done with the keyboard alone` |
| Nom, place, taille, couleur et autres réglages | oui | idem |
| Suivre ce que d'autres changent | oui | `a person and another program work on the same game` |
| Ouvrir un jeu reçu de Roblox | oui | `a game received from Roblox…` |
| Jouer, pause, arrêter, marcher, sauter, tourner la vue | oui | `a person plays the real game…` |
| Cliquer les boutons du jeu, objets, panneaux du décor | oui | idem |
| Sortie des scripts | oui, Console | `a script that fails…` |
| Deux joueurs (F7) | non | |
| Ajouter un bloc, un départ, un siège | non | |
| Couper, copier, coller entre deux endroits | non : Copier pose un double à côté | |
| Plein écran, cacher un panneau, grille, filtre des listes | non | |
| Ouvrir et changer un script, chercher, aller à la ligne d'une erreur | oui | `a script is opened, written, saved…` |
| Chercher dans tous les scripts, plier le code | non | |
| Convertir un script ou tout le jeu, Blood ↔ Luau | non : `studio convert` | |
| Envoyer le jeu, brouillon ou publié, numéro retapé | oui, sur un faux Roblox | `nothing is sent before…` |
| Écrire la clé dans la fenêtre | non : `ROBLOX_API_KEY` | |
| Recevoir un jeu de Roblox | non : `studio pull` | |
| Ouvrir, créer, enregistrer sous, par un dialogue de fichiers | non : `studio desk JEU`, `studio game` ; tout geste est déjà enregistré | |
| Compte Roblox, avatar et vêtements | non | |
| Outils ajoutés (l'ancienne ne les avait pas) | oui | `a tool shows, writes what it showed…` |
| Agents | non : `studio mcp`, `studio swarm` | |
| Sculta, Blood Photo, Bloodshot, film | non : `studio model`, `photo`, `film` | |

## Règles tenues

- Cette fenêtre n'écrit elle-même que deux choses : un script, en entier et jamais par-dessus celui d'un autre ; les lignes `place` et `version` de `studio.game`. Le reste finit en une commande de `build/bloodstudio-ops` (`studio/ops/README.md`). Pendant le geste, seule l'image bouge. `studio build` refait ensuite la place dans `build/`.
- Si quelqu'un d'autre a changé le jeu pendant un geste : autre objet, les deux changements restent ; même objet, le geste est refusé et son travail reste.
- Mêmes gestes, mêmes fichiers et même image, octet pour octet, dans la fenêtre et sans elle.
- Contraste de 4,5 au moins, boutons de 44 points à 8 points l'un de l'autre, textes de 14 points au moins, agrandis jusqu'à 150 %. Rien ne bouge tout seul : il n'y a pas de mouvement à réduire.

## Sans écran

`--gestes` suit un fichier, une ligne par geste, et rend une ligne de JSON (révision, objet choisi, annulations possibles). `--image` dessine la fenêtre. `--note FICHIER` écrit, dans ce même format, ce qu'une personne fait dans la vraie fenêtre. `--main` fait suivre le fichier par une souris et un clavier d'essai (XTEST) dans la vraie fenêtre ; `--image` relit alors l'écran.

```
down 420 300 [BOUTON] [shift] [ctrl]
move 500 360
up 500 360
key Left [shift] [ctrl]
size 1024 768
pause
lift NOM          la touche remonte ; sans cette ligne, elle remonte aussitôt
wait 1.5          le jeu que l'on joue avance de 1,5 seconde
```

Une partie suivie ainsi ne dépend pas de la vitesse de la machine : mêmes lignes, même état, même image, avec ou sans fenêtre. `--temps FICHIER` avec `--main` joue au contraire à l'heure réelle et écrit ce qu'a coûté chaque image, en millisecondes.

## Pourquoi X11 et pas `pkg/ui`

Essayé avec Blood 0.0.29 sous Linux : l'exemple de `blood guide ui` se construit, puis rend 2 avec « built without the wgpu-native v29 renderer ». `pkg/ui` demande là `wgpu-native` (Rust), un pilote Vulkan, et compile environ 12 000 lignes de C. Il chargerait aussi harfbuzz, freetype, fontconfig, wayland, xcb et glib. `gpu` passe par le même moteur. Avec `wgpu-native`, rien n'a été essayé. `motion` ne sert pas : rien n'est animé. `image` n'est pas pris : `render` écrit déjà les PNG.

Ici, `x11.blood` parle à l'écran par sa socket et `studio/render` dessine avec le processeur. Le programme ne charge que `libc` et `libm`.

`gl.c` est une seule ligne qui inclut celui de `render` : ses fonctions demandent les appels d'une carte graphique même quand le processeur dessine. Ils ne sont jamais appelés (`Gl.open(4)`).

## Mesures

RoyaumeMine, 774 blocs, fenêtre de 1280 x 800, 4 cœurs, sans carte graphique : 20 ms par image pendant un geste, 118 ms pour l'image fine quand la main s'arrête, 8 ms pour trouver l'objet touché, 56 ms pour tout relire après un changement.

En jeu, sans carte graphique, 4 cœurs, fenêtre de 1280 x 720 d'un écran virtuel, en marchant et en tournant la vue (de l'image demandée à l'image envoyée à l'écran) :

| Jeu | Médiane | 95 % | Pire |
| --- | --- | --- | --- |
| RoyaumeMine, 774 blocs | 25 ms | 30 ms | 36 ms |
| SkyJump, 773 objets | 24 ms | 26 ms | 29 ms |
| CoinRush | 20 ms | 25 ms | 65 ms, en tombant hors de la carte |
| RoyaumeMine, à côté d'un script | 21 ms | 21 ms | 24 ms |

Au-delà de 30 ms, l'image se dessine avec moins de points, puis redevient fine quand elle le peut ; en pause elle est entière. Le pas des scripts tourne dans un autre programme, en même temps. Pour refaire la mesure : `xvfb-run -s "-screen 0 1400x900x24" build/bloodstudio-desk JEU --taille 1280x720 --main GESTES.txt --temps temps.txt`.

## Limites

- Pendant une partie, ce qu'un autre programme change dans le jeu se voit à l'arrêt.
- En jeu : un seul joueur, un corps simple (ni avatar, ni vêtements), pas de son, pas de texte à écrire dans un champ du jeu, pas de caméra dirigée par un script. Un `ProximityPrompt` répond à sa touche, mais son étiquette ne se montre pas. Les émojis d'un texte gardent leur place, vides.
- Un texte du jeu peut rester en retard d'un changement : quand un autre écran change au même instant, `studio/sim/existing_gui.blood` ne redit pas la ligne.

- Linux avec X11, ou Wayland par XWayland. Le langage de Wayland n'est pas écrit : sur un Wayland sans XWayland, la fenêtre le dit et s'arrête. Essayé seulement sur un écran virtuel (Xvfb) ; ni vrai bureau, ni Wayland, ni écran tactile. Le doigt compte sur X11, qui en fait une souris ; pas de geste à deux doigts.
- Pas de macOS ni de Windows.
- Pas d'accents composés par deux touches, pas de lecteur d'écran. Coller plus de 1 Mio, ou un texte que l'autre programme envoie en morceaux, ne fait rien.
- Dans une valeur des réglages, le curseur reste au bout de ce que l'on écrit. Dans un script, un changement fait ici n'est pas dans `studio undo` : son historique vit tant que le script reste ouvert.
- La ligne de Blood d'une erreur en marche est retrouvée par les mots de la ligne de Luau. Sans ressemblance suffisante, la ligne de Luau est dite, et rien n'est marqué.
- Un modèle posé garde sa taille. Dans un jeu reçu de Roblox, un modèle entier ne se tourne pas ; un bloc, oui.
- Un jeu reçu montre ses 4 000 premiers objets ; au-delà, un objet se voit mais ne se choisit pas.
- L'historique est une liste à lire : on revient en arrière pas à pas.

## Preuves

`blood test desk`, depuis `studio/`, avec les programmes de `build/` à jour et `xvfb-run` installé. Une épreuve sans `xvfb-run` échoue, elle n'est pas passée sous silence.

| Fichier | Rôle |
| --- | --- |
| `x11.blood` | la fenêtre, ses événements, la main d'essai |
| `window.blood` | la boucle : attendre, dessiner, regarder si le jeu a changé |
| `desk.blood` | ce que fait chaque geste |
| `look.blood` | où est chaque bouton, et le dessin |
| `game.blood`, `ask.blood` | le jeu lu par `ops`, `build` et `play` |
| `letters.blood`, `sheet.blood` | lettres et formes |
| `gesture.blood` | les gestes écrits en lignes |
| `play.blood`, `link.blood` | la partie jouée, et les programmes derrière elle |
| `walk.blood` | le corps : marcher, sauter, se heurter |
| `faces.blood`, `boards.blood` | les écrans du jeu, et ceux du décor |
| `code.blood`, `code_look.blood` | les scripts : le texte, puis son dessin |
| `bench.blood` | les outils ajoutés, et l'envoi |
