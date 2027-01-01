# Icônes, miniatures et petites images

[Sommaire](../README.md#toutes-les-pages)

## Dans un jeu

Un fichier `images/NOM.photo` décrit une image. `studio make` joue la partie, prend la vue et pose le titre. Un jeu fait depuis une fiche en a déjà deux.

```
kind thumbnail        ou icon
title MaMine
play Histoire         une partie de play/
yaw 30                autour de la scène, en degrés
pitch 24              vers le bas
distance 0.7          plus petit : plus près
glow 20               brightness contrast saturation vignette rays glow
```

```sh
build/studio make games/CoinRush
```

Les images sont dans `games/CoinRush/build/media/` : 1920 x 1080 pour une miniature, 512 x 512 pour une icône. Peu de mots dans le titre : il se lit en tout petit.

Sans jeu, retoucher un PNG, empiler des calques, détourer un héros, lui mettre un contour et une ombre, régler des courbes, ou faire dix vignettes depuis une table : [studio/paint](../studio/paint/README.md).

## Planches d'effets, intérieurs, calques

`build/bloodstudio-art` dessine sans jeu et sans réseau.

```sh
build/bloodstudio-art vfx gen --kind burst --color '#ffb400' --seed 1 --out build/burst.png
build/bloodstudio-art vfx check build/burst.png --mode oneshot
build/bloodstudio-art vfx presets
build/bloodstudio-art vfx chain --preset lift-beam --seed 1 --out build/lift
build/bloodstudio-art interior gen --seed 7 --rooms 8 --out build/ship
build/bloodstudio-art craft new --size 1920x1080 --out build/work.craft.json
build/bloodstudio-art thumbs brief --name "Jump Lab" --kind thumbnail --genre obby --core-loop "jump to the finish"
build/bloodstudio-art thumbs generate --kind icon --name "Jump Lab" --dry-run
```

- `vfx chain` : une planche de 16 images, un aperçu et les réglages Roblox qui vont avec.
- `interior` : un vaisseau de 6 à 12 salles, en plan et en 3D. La même graine donne les mêmes salles.
- `thumbs` écrit un texte pour un service d'images. `--dry-run` n'envoie rien ; seul `--live` appelle un service **payant**, avec sa clé dans `GEMINI_API_KEY` ou `OPENAI_API_KEY`. Elle ne va ni dans un argument, ni sur le disque. Avant le 1er janvier 2027, elle restait dans `SORTIE.response.json.curl`, à côté de l'image : effacer ce fichier et changer la clé.

Pour du pixel art : [studio/pixel](../studio/pixel/README.md). Pour une matière : [studio/texture](../studio/texture/README.md). Pour une vidéo : [FILMS](FILMS.md).

## Blood Photo, l'atelier d'avant

Il s'ouvre par `BloodPhoto.desktop`, ou par **Plugins → Blood Photo** dans [l'ancienne fenêtre](DESKTOP.md). Il recadre et éclaire un PNG, compare deux versions A et B, puis écrit un nouveau fichier.

Une IA s'en sert dans sa copie d'un projet Rojo ([AGENTS](AGENTS.md)). Mettre l'image sous le nom `frame.png` dans `build/photos/` de la copie, puis :

```sh à la main
node agents/bloodstudio.mjs photo frame cover --workspace scout --format thumbnail --title "GO!" --zoom 125 --contrast 32 --glow 20
node agents/bloodstudio.mjs photo frame badge --workspace scout --format icon
node agents/bloodstudio.mjs config --workspace scout --photo-preview
```

| Réglage | Valeurs | Sans rien |
| --- | --- | --- |
| `--format` | `thumbnail` ou `icon` | `thumbnail` |
| `--zoom` | 100 à 300 | 100 |
| `--x`, `--y` | 0 à 100 | 50 |
| `--brightness`, `--contrast`, `--saturation` | −100 à 100 | 0 |
| `--vignette`, `--rays`, `--glow` | 0 à 100 | 0 |
| `--title` | une ligne, 80 octets | vide |

`--photo-preview` permet à l'IA de **voir** les images, donc de les envoyer à son fournisseur. Sans lui, elle ne reçoit que du texte. Un fichier existant n'est jamais remplacé. PNG seulement, 16 Mio au plus.

Son moteur, `build/bloodstudio-photo`, est en Blood et sans bibliothèque : c'est `studio/paint` sous l'ancien nom. Un emoji du titre y devient une étoile.
