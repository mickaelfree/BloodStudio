# desk : la fenêtre du studio, en Blood

```sh
bash tools/build-tools.sh desk ops
build/studio desk games/Mine                    # la fenêtre
build/studio desk games/Mine --texte 150 --clair
build/bloodstudio-desk games/Mine --gestes GESTES.txt --image fenetre.png   # sans écran
```

La scène, la liste des objets, les réglages de l'objet choisi, l'historique et le bouton Jouer. Un changement fait par une IA ou un autre programme apparaît en une demi-seconde environ, sans rien faire.

L'ancienne fenêtre (`studio/native`) reste en place : elle joue, édite du code et publie ; celle-ci pas encore.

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
| Jouer | bouton | J ou F5 |
| Textes plus grands | | Ctrl + et Ctrl − |
| Abandonner | | Échap, même au milieu d'un geste |

Un pas vaut 0,5 stud ; en tirant avec Ctrl, 0,1. Un geste est une seule annulation ; les touches qui se suivent à moins de 0,7 seconde aussi.

## Règles tenues

- Rien ici n'écrit un fichier du jeu. Chaque geste finit en une commande de `build/bloodstudio-ops` (`studio/ops/README.md`). Pendant le geste, seule l'image bouge. `studio build` refait ensuite la place dans `build/`.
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
```

## Pourquoi X11 et pas `pkg/ui`

Essayé avec Blood 0.0.29 sous Linux : l'exemple de `blood guide ui` se construit, puis rend 2 avec « built without the wgpu-native v29 renderer ». `pkg/ui` demande là `wgpu-native` (Rust), un pilote Vulkan, et compile environ 12 000 lignes de C. Il chargerait aussi harfbuzz, freetype, fontconfig, wayland, xcb et glib. `gpu` passe par le même moteur. Avec `wgpu-native`, rien n'a été essayé. `motion` ne sert pas : rien n'est animé. `image` n'est pas pris : `render` écrit déjà les PNG.

Ici, `x11.blood` parle à l'écran par sa socket et `studio/render` dessine avec le processeur. Le programme ne charge que `libc` et `libm`.

`gl.c` est une seule ligne qui inclut celui de `render` : ses fonctions demandent les appels d'une carte graphique même quand le processeur dessine. Ils ne sont jamais appelés (`Gl.open(4)`).

## Mesures

RoyaumeMine, 774 blocs, fenêtre de 1280 x 800, 4 cœurs, sans carte graphique : 20 ms par image pendant un geste, 118 ms pour l'image fine quand la main s'arrête, 8 ms pour trouver l'objet touché, 56 ms pour tout relire après un changement.

## Limites

- Linux avec X11, ou Wayland par XWayland. Essayé seulement sur un écran virtuel (Xvfb) ; ni vrai bureau, ni Wayland, ni écran tactile. Le doigt compte sur X11, qui en fait une souris ; pas de geste à deux doigts.
- Pas de macOS ni de Windows.
- Jouer lance les parties de `play/` et dit le résultat ; on ne joue pas soi-même dans cette fenêtre.
- Pas de copier-coller de texte, pas d'accents composés par deux touches, pas de lecteur d'écran.
- Le curseur reste au bout du texte que l'on écrit.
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
