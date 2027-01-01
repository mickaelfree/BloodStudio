# Animer un corps

Le but, les contrôles et les commandes : [`docs/ANIMATIONS.md`](../../docs/ANIMATIONS.md). Le jeu joue ces mouvements avec le kit `mouvements`.

| Fichier | Ce qu'il fait |
| --- | --- |
| `read.blood` | lit `anims/NOM.anim` |
| `solve.blood` | des mots aux quinze pièces du corps R15 : bras, jambes, prises |
| `blocks.blood` | le même moment en R6, sans coude ni genou |
| `check.blood` | ce qui est refusé, mesuré soixante fois par seconde |
| `module.blood` | les mouvements pour le kit |
| `cli/` | la commande et les images |

## Ce que les mains tiennent, où les pieds montent

```
outil Main_G 0 0.95 0.18              un point de l'outil tenu à droite : à droite, devant, au-dessus de sa poignée
point Poignee -2.00 1.60 4.50         un point du décor, depuis le sol sous le départ
bloc marche -0.40 1.20 0.75 1 1 0.2   ce qui est dessiné autour : milieu, puis largeur, longueur, hauteur
prise main_g 0.36 1.34 Poignee 0.26   la main y est de 0.36 à 1.34 s ; elle y va et la quitte en 0.26 s
appui pied_g 0.62 1.34 Marche         le pied est posé sur ce point
assis 1.70 2.70                       le siège le porte : pas d'équilibre à contrôler
pose 1.32
  tour 20                             le jeu l'a tourné de 20 degrés vers la gauche
  pied_d sol -0.95 3.05 1.70          une place depuis le départ, et non depuis le corps
  fer 34 30 18                        où pointe l'outil : à gauche, vers le haut, penché
```

Refusé en plus : une main à plus de 0,1 stud de ce qu'elle tient, en R15 ou en R6 ; un corps qui traverse un `bloc`.

## Voir ce que le jeu montre

`anim DOSSIER --suite FICHIER` dessine les lignes `# suite NOM TEMPS PIÈCES` qu'un script a écrites pendant `studio play`. `kits/tests/mouvements/code/client/Hands.blood` les écrit : `say Ana film NOM 1.2` prend l'image à 1,2 s, `+1.2` à 1,2 s du prochain mouvement. Une partie garde peu de texte : une image par partie, le même NOM pour toutes.
