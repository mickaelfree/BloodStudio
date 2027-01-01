# Animer un corps

Le but, les contrôles et les commandes : [`docs/ANIMATIONS.md`](../../docs/ANIMATIONS.md). Le jeu joue ces mouvements avec le kit `mouvements`.

| Fichier | Ce qu'il fait |
| --- | --- |
| `read.blood` | lit `anims/NOM.anim` |
| `solve.blood` | des mots aux quinze pièces du corps R15 : bras, jambes, prises |
| `blocks.blood` | le même moment en R6, sans coude ni genou |
| `check.blood` | ce qui est refusé, mesuré soixante fois par seconde |
| `recipe.blood` | une fiche de deux mots aux poses d'un mouvement |
| `coach.blood`, `sketch.blood` | le contrôleur et ses dessins |
| `skeleton.blood` | les points d'un squelette complet |
| `module.blood` | les mouvements pour le kit |
| `edit.blood` | un changement du texte : tirer, copier, retourner, nommer… |
| `chain.blood` | un mouvement puis un autre, mêlés comme le kit le fait |
| `trace.blood` | un corps trouvé dans une image |
| `moments.blood` | le script qui lance les sons et les effets des repères |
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

Une planche montre le corps mince quand une ligne porte la marque `4` : les épreuves l'écrivent pour `say Zed body Mince`. La partie doit avoir un `say` après l'heure filmée, sinon elle s'arrête avant.

## Un mouvement en deux mots

```
geste saluer          saluer, montrer, applaudir, oui, non, frapper, ramasser, pousser, feter, reverence
nom bonjour           le fichier anims/bonjour.anim ; sans cette ligne, le nom du geste
main gauche           tout change de côté
force 1.2             de 0.5, petit, à 1.3, ample
duree 2               en secondes
fois 3                combien de fois
```

`anim DOSSIER --neuf FICHE` écrit le mouvement, le contrôle et le dessine. Seule la ligne `geste` est obligatoire. Le fichier se change ensuite à la main : la fiche ne l'écrase plus.

`anim kits/mouvements --avec games/NOM --code games/NOM/code/shared/MouvementsPoses.blood` : les mouvements du jeu avec ceux du kit ; à nom égal, celui du jeu gagne.

## Changer un mouvement

```
studio anim geste games/NOM/anims/epee.anim                          ce que dit le geste, en JSON
studio anim geste FICHIER --do 'tirer main_d 0.25 0.9 1.4 3.2'       la main droite là, depuis le sol sous le départ : à droite, devant, en haut
studio anim geste FICHIER --do 'copier 0 0.8' --do 'retourner 0.8' --write
studio anim geste FICHIER --undo                                     et --redo
studio anim geste FICHIER --changes                                  tout ce qu'on peut demander
studio anim geste FICHIER --neuf 'geste saluer; main gauche' --write ou --neuf debout, ou --comme AUTRE.anim
studio anim geste FICHIER --suite AUTRE.anim --fondu 0.2             les deux à la suite : main qui saute, pied qui glisse, meilleur fondu
```

Sans `--write`, rien n'est écrit. `--at RÉVISION` refuse si quelqu'un d'autre a écrit depuis ; `--drag NOM` réunit plusieurs changements en une annulation. Les lignes qu'on ne touche pas, remarques comprises, restent telles quelles. Un corps tiré trop loin s'arrête à ses limites ; `notes` dit laquelle. `--coach` ajoute les remarques, `--film` le corps à chaque image, `--a T` un seul instant. C'est la commande de la page Gestes de `studio desk`.

Dans le fichier : `repere contact 0.25 lame son=Coup effet=Eclat` nomme un `Sound` et un `ParticleEmitter` (ou une `Attachment` qui en porte) du jeu ; `fondu 0.2` dit en combien de temps on entre dans ce geste.

```
studio anim installe games/NOM                 le kit, les gestes du jeu, et GestesMoments qui lance sons et effets
studio anim joue games/NOM epee --suite pied   ce que les scripts du jeu en font, sur une copie, et l'écart avec le dessin ; `--film` donne aussi le corps
studio anim calque games/NOM/anims/salut.anim DESSIN.png… --vu face --pas 0.25 --write
studio anim bete games/NOM/creatures/galet.creature --geste marche --do 'tirer pince_d 0.2 1.6 2 1.7' --write
```

`joue` ajoute ce que le simulateur n'a pas : des articulations, et l'avancée que la physique de Roblox donne. `calque` cherche la tête, les mains et les pieds d'un corps droit sur un fond uni ; à partir de cinq images, ce qui ne bouge pas est le fond, ou `--fond VIDE.png`. Il dessine ce qu'il a trouvé dans `build/anims/NOM-calque.png`, et `guessed` dit ce qu'il a deviné. Épreuve : sur nos corps dessinés en bâtons, bras à 22 degrés près, jambes à 12.

## Le contrôleur

`anim coach DOSSIER/anims/NOM.anim` relit chaque pose : le défaut, son instant, sa mesure et quoi changer. En plus des refus de `check.blood` : arme dans le sol, coup sans élan ou sans retombée, membre qui part avant le bassin, mauvais côté, pose trop proche de la précédente. Il rend 2 s'il reste une faute, 0 sinon ; les conseils ne comptent pas.

Il dessine `NOM-atelier.png` : côté gauche bleu, côté droit orange, milieu gris, squelette par-dessus, et l'ombre de chaque pose à 120 points. Un pied dans le sol ou qui glisse est corrigé dans `NOM-corrige.anim`, avec `NOM-avant.png` et `NOM-apres.png` ; l'original n'est jamais touché. Les autres défauts ont un conseil, pas de correction automatique.

`anim DOSSIER --planche` : une pose par mouvement, en noir, et les paires qui se ressemblent trop. C'est une mesure de différence : savoir si une pose se lit reste à l'œil.

## Un corps, deux corps

`anim DOSSIER --squelette NOM.points` : les points d'un squelette complet (`image 0.1`, puis `main_d DROITE DEVANT HAUT`…) deviennent un mouvement. La direction des membres est gardée, pas les longueurs. L'écart est donné pour quinze pièces et pour six blocs. Épreuve : bras 6 degrés, jambes 8, dos 6 au plus sur quinze pièces ; 45, 20 et 12 sur six blocs, qui n'ont ni coude ni genou.

Le coin d'un tibia peut entrer de 0,2 stud dans le sol quand le talon est levé ; au-delà, c'est refusé.

À six blocs, le haut du bras se décale à l'épaule pour que la main arrive au même point, 0,95 stud au plus. `coach` dit l'écart des mains et de l'arme entre les deux corps : au pire de `epee`, l'arme était à 1,80 stud, elle est à 1,15.

`kits/mouvements/atelier` : trois mouvements d'essai qui ne sont pas dans le kit, `degainer`, `genou` et `trio` (trois coups enchaînés). Les prendre : `--avec`.

## Ce que le kit tient en jeu

Mesuré à chaque image, 60 fois par seconde, par les parties `Monte*`, `Vise*` et `Pas*` de `kits/tests/mouvements`, sur quatre corps : R15, R6, R15 plus grand d'un quart, et un corps mince aux jambes longues.

| | Limite de l'épreuve |
| --- | --- |
| Main sur la poignée, le volant ou l'outil | 0,1 stud |
| Pied posé, sur le sol ou sur une marche | glisse de 0,03 stud au plus, 0,09 en R6 |
| Toutes les articulations du corps R15 | celles de `check.blood`, à 5 degrés près |
| Main d'une image à la suivante | sa vitesse change de 0,35 stud par image au plus |
| Pas, de 3 à 24 studs par seconde | le pied qui porte glisse de 0,085 stud au plus, 0,1 en R6 |
| Repères (`entre`, `contact`…) | dits à l'image même, 17 ms au plus |

- `marche` et `course` sont mélangées selon la vitesse, sur le même pied ; la cadence suit la vitesse. Les événements de pas portent le nom `marche` ou `course`.
- Un outil va à sa nouvelle cible à 420 degrés par seconde au plus : un pointeur qui saute ne casse pas le bras.
- Calme : avec l'attribut `MoinsAnimations` du joueur ou le choix de Roblox, rien ne se balance au repos et les bras bougent moins de la moitié.
- Coût, vingt corps, dans le simulateur sur un cœur : 2 µs par corps et par image au repos, 7 en course, 15 en marche, 57 en visant. Au-delà de `Settings.Near` (70 studs), une image sur deux, puis sur quatre, sans correction des pieds.

Non vérifié : rien de ceci n'a tourné dans Roblox. Le corps mince est dessiné par nous, pas mesuré dans un fichier de Roblox.
