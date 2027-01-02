# Miniatures et icônes en Blood

`build/bloodstudio-paint` remplace `bloodstudio-photo` sans pango, cairo ni libpng. Il prend les mêmes onze mots, lit un PNG et en rend un autre, ou dit une phrase claire et s'arrête avec un code différent de 0.

```sh
bash tools/build-tools.sh paint
build/bloodstudio-paint thumbnail 100 50 50 4 12 18 20 25 20 "Forêt à Noël" < scene.png > miniature.png
build/bloodstudio-paint icon 100 50 50 0 0 0 0 0 0 "MINE" --font luckiest-guy < scene.png > icone.png
build/bloodstudio-paint layers affiche.layers > affiche.png
```

- Sans titre, chaque pixel est celui de l'ancien outil.
- Le titre utilise les polices de `studio/ui/fonts` : même image sur toutes les machines. Il passe sur deux ou trois lignes quand les lettres y gagnent au moins 20 %.
- Un signe qu'aucune police ne dessine (emoji, chinois), un titre illisible car trop long, une image abîmée : une phrase, jamais une image.
- Les polices sont cherchées dans `ui-fonts/` à côté du programme, puis dans `studio/ui/fonts`.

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
  zoom 200
  align 100 50
  fade up
layer text
  text Le Château Sucré
  font luckiest-guy
  box 100 60 1720 430
```

| Mot | Calque | Valeur |
| --- | --- | --- |
| `box` | tous | gauche, haut, largeur, hauteur ; sinon toute l'image |
| `mode` | tous | normal, multiply, screen, overlay, add, darken, lighten |
| `opacity` | tous | 0 à 100 |
| `blur`, `corner` | tous | pixels |
| `mask` | tous | un PNG : blanc montre, noir cache |
| `fade` | tous | côté où le calque disparaît : up, down, left, right |
| `color`, `angle` | color, text | une couleur ou un dégradé `#RRGGBB` ou `#RRGGBBAA` ; 0 descend, 90 va à droite |
| `file`, `fit` | image | cover, contain ou stretch |
| `align X Y` | image | deux pourcentages entiers de 0 à 100, par défaut `50 50` |
| `zoom N` | image avec `fit cover` | pourcentage entier de 100 à 400, par défaut `100` |
| `text`, `font`, `lines`, `edge` | text | le texte, sa police, ses lignes au plus, la couleur du contour |
| `outline`, `shadow`, `drop`, `soft` | text | contour, ombre, sa descente, sa douceur, en % de la taille des lettres |

Avec `cover` (par défaut), `zoom 200` prend la moitié de la largeur et de la hauteur du cadrage initial, au pixel près. Dans l’exemple, `align 100 50` garde le bord droit et centre la coupe en hauteur. Sans `align`, le zoom reste centré. Chaque calque garde ses propres réglages. Le PNG source reste intact et le masque couvre toujours la boîte entière.

Avec `contain`, `align 0 100` place l’image entière en bas à gauche de sa boîte. Le moteur refuse `zoom` avec `contain` ou `stretch`, et `align` avec `stretch`. Chaque calque accepte au plus une ligne `zoom` et une ligne `align`.
