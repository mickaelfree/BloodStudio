# Miniatures et icônes en Blood

`build/bloodstudio-paint` prend les onze mots de l'ancien Blood Photo, lit un PNG et en rend un autre, ou dit une phrase claire et s'arrête avec un code différent de 0. `build/bloodstudio-photo` est le même programme sous l'ancien nom, pour l'ancienne fenêtre et `agents/`. Aucune bibliothèque : la libc seulement.

```sh
bash tools/build-tools.sh paint
build/bloodstudio-paint thumbnail 100 50 50 4 12 18 20 25 20 "Forêt à Noël" < scene.png > miniature.png
build/bloodstudio-paint icon 100 50 50 0 0 0 0 0 0 "MINE" --font luckiest-guy < scene.png > icone.png
build/bloodstudio-paint layers affiche.layers > affiche.png
build/bloodstudio-paint cut 12 < heros.png > heros-seul.png
build/bloodstudio-paint lots affiche.layers table.txt sorties/
```

- Sans titre, chaque pixel est celui de l'ancien outil, sauf pour un PNG de 16 bits : l'ancien le prenait pour de la lumière linéaire et le rendait trop clair.
- PNG lus : 1 à 16 bits, gris, couleurs, palette, transparence, entrelacés.
- Le titre utilise les polices de `studio/ui/fonts` : même image sur toutes les machines. Il passe sur deux ou trois lignes quand les lettres y gagnent au moins 20 %.
- Un emoji qu'aucune police ne dessine devient une étoile, et la ligne d'erreur dit lequel. Une lettre sans police (chinois), un titre illisible car trop long, une image abîmée : une phrase, jamais une image.
- Les polices sont cherchées dans `ui-fonts/` à côté du programme, puis dans `studio/ui/fonts`.

Comparer avec l'ancien programme en C (il faut pango et libpng) : `build/studio proof build photo-c`, puis `blood test paint` dans `studio/`.

## Calques

Un texte, le calque du fond d'abord. Les images sont des PNG du même dossier.

```
size 1920 1080
layer color
  color #3A1B7A #FF7AB8
  angle 30
layer image
  file scene.png
  box 0 300 1920 780
  fade up
layer text
  text Le Château Sucré
  font luckiest-guy
  box 100 60 1720 430
```

| Mot | Calque | Valeur |
| --- | --- | --- |
| `size` | l'image | largeur et hauteur, ou `thumbnail` (1920 x 1080), ou `icon` (512 x 512) |
| `box` | tous | gauche, haut, largeur, hauteur ; sinon toute l'image |
| `mode` | tous sauf adjust | normal, multiply, screen, overlay, add, darken, lighten, soft-light, hard-light, dodge, burn |
| `opacity` | tous | 0 à 100 |
| `corner` | tous | pixels |
| `mask` | tous | un PNG : blanc montre, noir cache |
| `fade` | tous | côté où le calque disparaît : up, down, left, right |
| `blur` | tous sauf adjust | pixels |
| `rotate`, `flip` | tous sauf adjust | degrés vers la droite ; `yes` pour un miroir |
| `outline`, `shadow`, `drop`, `soft` | tous sauf adjust | contour, ombre, sa descente, sa douceur : en % des lettres pour un texte, du petit côté de la boîte sinon |
| `edge`, `dark` | tous sauf adjust | couleur du contour, couleur de l'ombre |
| `glow` | tous sauf adjust | une lumière autour de la forme : couleur, puis taille en % |
| `color` | color, text, rays | une couleur ou un dégradé `#RRGGBB` ou `#RRGGBBAA` ; pour rays, le rayon et l'entre-deux |
| `angle` | color, rays | 0 descend, 90 va à droite |
| `count`, `center` | rays | nombre de rayons, leur centre en % de la boîte |
| `file`, `fit` | image | cover, contain ou stretch |
| `crop` | image | la partie du fichier à prendre : gauche, haut, largeur, hauteur |
| `cut` | image | enlève le fond qui touche le bord, force de 1 à 100 (commencer à 10) ; `cut 10 holes` vide aussi les trous ; voir plus bas |
| `brightness`, `contrast`, `saturation`, `hue` | image, adjust | -100 à 100 ; hue en degrés, -180 à 180 |
| `curve` | image, adjust | des points entrée sortie de 0 à 255 : `curve 0 0 70 46 190 214 255 255` ; `curve red …` pour une seule couleur |
| `text`, `font`, `lines` | text | le texte, sa police, ses lignes au plus |

`layer adjust` change tout ce qui est dessous, dans sa boîte.

## Le détourage

`cut` devine le fond derrière chaque point du sujet, d'après ce qui l'entoure. Un ciel en dégradé, une ombre douce et un fond qui a du grain partent ; les cheveux gardent leur douceur ; un verre devient transparent quand le fond se voit changer à travers lui. Dix images fabriquées au contour connu (`cut_tests.blood`, 40 000 pixels chacune) donnent l'écart, en pixels entiers :

| Image | Avant | Maintenant |
| --- | --- | --- |
| fond uni | 12 | 1 |
| ciel en dégradé | 1816 | 5 |
| ombre douce au sol | 209 | 9 |
| verre | 2800 | 142 |
| cheveux | 2190 | 25 |
| fond presque de la couleur du héros | 4657 | 15 |
| ciel et sol | 25 | 3 |
| fond qui a du grain | 1816 | 46 |
| héros coupé par le bord | 7634 | 5 |
| verre, ombre et cheveux ensemble | 3216 | 274 |

Quand ce n'est pas sûr, l'outil garde, le dit sur la ligne d'erreur avec la place, et le montre : `cut 12 doute carte.png` écrit l'image en gris avec, en jaune, ce qui est peut-être un verre ; en rouge, ce qui a presque la couleur du fond ; en bleu, le fond vu dans un trou du sujet (`holes` l'enlève). Un verre devant un fond d'une seule couleur ne se reconnaît pas : il est gardé plein, en rouge. Un fond à motifs (briques, feuillage) se coupe d'après ses couleurs seules : l'outil le dit aussi.

## Une vignette

```
size thumbnail
layer image
  file scene.png
  blur 6
layer rays
  color #FFE45CCC #FF8A1E22
  count 22
  center 66 55
  mode soft-light
layer adjust
  curve 0 0 70 46 190 214 255 255
  saturation 15
layer image
  file heros.png
  cut 12
  box 1010 130 640 900
  outline 2
  glow #FFF3A0 5
  drop 2
  soft 4
  rotate -6
layer text
  text {titre}
  font luckiest-guy
  box 50 120 1000 540
  lines 2
  outline 8
  rotate -4
```

`lots` fait une image par ligne d'une table. La première case nomme le fichier ; `{titre}` prend la case de sa colonne. Une ligne ratée est dite et n'arrête pas les autres ; le code est alors 1.

```
nom    | titre
plonge | PLONGE au FOND!
mine   | CREUSE plus BAS!
```
