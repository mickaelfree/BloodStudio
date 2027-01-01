# Pixel art

```sh
build/studio pixel recettes            # ce que les recettes savent dessiner, leurs réglages, les rampes
build/studio pixel JEU                 # les planches de JEU/pixels/
build/studio pixel JEU NOM             # planche, coordonnées, aperçu, défauts
build/studio pixel JEU NOM --code      # écrit aussi code/shared/PlancheNOM.blood pour le kit
build/studio pixel JEU NOM --fige DESSIN   # le dessin d'une recette en lettres, à retoucher
```

Dans `JEU/build/pixels/` : `NOM.png` à envoyer sur Roblox (puis `NOM-2.png`…, 1024 pixels au plus), `NOM-grand.png` et `NOM-apercu.png` (animé) à regarder, `NOM.json`.

Rien n'est flou : un pixel prend une seule couleur de la palette, et chaque direction est dessinée, jamais tournée. Même fichier, mêmes octets.

## Un fichier `pixels/NOM.pixel`

```
dit un patrouilleur et sa tourelle
fond #2c83ad                     la couleur du jeu derrière, pour juger le contraste
lumiere haut_gauche              haut, haut_droite, gauche, droite ou trois nombres
rampe acier #2b3152 … #cfdfdc    remplace une rampe, de la plus sombre à la plus claire
couleur a #cc4048 rouge_vif      une lettre pour dessiner à la main ; `couleur b acier3` prend une couleur connue

dessin coque
  taille 56 56
  vue dessus                     trois_quarts [degrés], cote
  directions 16                  1, 4, 8, 16, 32 ; 0 vers le haut, puis comme une montre
  recette bateau long 46 coque rouille
  ombre oui                      posée sur le sol
  contour non
  pied 28 28                     le point 0 de la recette ; au milieu sinon
  anime houle 6 vitesse 8        sans cette ligne : tous les mouvements de la recette
  ancre drapeau 30 12 fixe       [MOUVEMENT [NUMÉRO]] [direction N] à la fin
  seul b                         cette couleur peut être un pixel isolé
  calque retouche                par-dessus la recette ; `dessous` : derrière
    image houle 2 direction 3    sans rien : toutes les images ; la dernière qui convient gagne
|......ab......|
    fichier voile.png            une image d'un autre logiciel, à la taille du dessin

apercu 112 96 x6 6               largeur, hauteur, agrandissement, secondes
  pose mer partout joue houle
  pose coque 60 46 direction 2
  pose sillage sur coque poupe dessous
  pose tourelle sur coque tourelle tourne 6 joue tir
```

Exemples : [`kits/pixel/pixels/`](../../kits/pixel/pixels), à copier dans le dossier `pixels/` du jeu.

## Défauts

`hors_palette`, `ancrage` (une ancre `fixe` qui bouge) et `planche` (trop grande) sont graves : réponse `ok: false`. `pixel_isole`, `contraste` et `coupe` sont à regarder.

## Limites

- De trois quarts, une tourelle posée devant une cabine est toujours montrée par-dessus elle, même quand le bateau s'éloigne. Vu du dessus, pas de problème.
- `studio ux` ne dessine pas les images d'un jeu : regarder l'aperçu.
