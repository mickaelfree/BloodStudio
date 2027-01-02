# Des matières qui se répètent sans couture

```
studio texture FICHE.texture [DOSSIER]       les quatre images et une planche, dans build/textures par défaut
studio texture pierre [DOSSIER]              pareil avec une matière du dépôt (matieres/)
studio texture --atlas NOM DOSSIER FICHE…    de 1 à 16 matières dans les mêmes images, et NOM.json pour leurs places
studio texture --sol DOSSIER FICHE…          un sol de 200 studs par matière, vu par un joueur et du dessus, et sa répétition
studio texture --carrosserie DOSSIER FICHE…  une même voiture en une à trois matières, et ce que chaque canal perd
studio texture --piece DOSSIER FAMILLE     une pièce à arcades habillée d'une famille (aquarelle)
studio texture --photo IMAGE, --proche IMAGE, --famille NOM, --regard, --avec, --meteo : voir GRAPHE.md
studio texture --list                        matières, calques, et chaque réglage avec ses limites
```

Une fiche est une `.texture` (des calques, décrits ici) ou un `.graphe` (des nœuds : [GRAPHE.md](GRAPHE.md)). Cinquante graphes sont dans `matieres/`.

`--sans-planche` écrit seulement les images. `--taille N` change le nombre de pixels d'un côté : 64, 128, 256, 512 ou 1024. `--rbxm` écrit aussi la `MaterialVariant` seule, prête à recevoir ses numéros. `--garde DOSSIER` garde les étapes, voir plus bas.

La planche montre la matière sur une boule, un cube et un sol, de jour puis de nuit, et chaque image répétée deux fois dans les deux sens. Elle est dessinée par `studio/render`, à partir d'une vraie place Roblox avec une `MaterialVariant`. Le processeur la dessine. `BLOODSTUDIO_ENGINE=gpu` demande la carte graphique ; si elle manque, la planche n'a que les images, et la réponse contient `sans_vue`.

Un sol par genre : `simulateur-terre`, `combat-paves`, `tycoon-beton`, `obby-damier`, `course-asphalte`. Un par style : `mine-roche`, `foret-sousbois`, `bonbon-sucre`, `espace-pont`, `pirate-pont`, `arene-dalles`, `grimoire-cuir`. Une famille peinte, `aquarelle-` : voir plus bas. Pour un véhicule : `carrosserie-peinte`, `carrosserie-rouille`, `carrosserie-carbone`. Simples : `pierre`, `planches`, `briques`, `herbe`, `neige`, `metal`, `tissu`.

## La fiche

```
matiere Mur moussu
taille 512                   # pixels
studs 8                      # ce que couvre un carreau
graine 4
ombre 0.5                    # creux assombris dans la couleur
fond #4d463d 0.95 0          # couleur, rugosité, métal

calque pierre
  colonnes 5
  rangs 6
  joint 0.14                 # studs
  couleurs #857d72 #6f6b66   # de 1 à 8, tirées au hasard ou mélangées
  relief 0.34                # studs
  rugosite 0.7 0.95

calque bruit
  couleurs #47552c #74823f
  masque bas 0.5 0.4         # seulement dans les creux
  opacite 0.85
```

- Un calque par couche, de bas en haut, seize au plus. Un `#` suivi d'un espace commence une remarque.
- Calques : `bruit`, `briques`, `planches`, `pierre`, `herbe`, `neige`, `metal`, `tissu`, `bonbon`, `pepites`, `pois`, `usure` (bords qui dépassent), `salete` (creux), `mousse`, `flaques`, `pinceau` (touches peintes), `carreaux` (dessins géométriques).
- Partout : `couleurs`, `relief`, `rugosite MIN MAX`, `brillant` (métal), `opacite`, `comble` (efface le relief du dessous), `graine`, `melange normal|multiplie|ajoute`, `masque`.
- Masques, quatre au plus par calque, multipliés entre eux, `inverse` à la fin pour retourner : `bruit VAGUES SEUIL DOUX`, `aretes SEUIL DOUX`, `creux SEUIL DOUX`, `haut SEUIL DOUX`, `bas SEUIL DOUX`, `cases PART` (une part des briques, pierres ou lames).
- `mousse` : `force` est la part couverte, à peu près. Elle prend ce qui dépasse ; avec `mur 1`, les bords tournés vers le haut de l'image.
- `flaques` : `force` est la part sous l'eau. L'eau prend les creux, aplatit le relief, devient lisse, et `humide` fonce le sol autour. Ses `couleurs` cachent le fond selon `opacite` (0.7).
- `pinceau` : `sens` en degrés, `desordre` les écarte ; une `opacite` faible laisse voir le lavis dessous.
- `carreaux` : trois couleurs, fond, formes et traits. `dessin` : 0 étoile, 1 rosace, 2 cercles croisés, 3 losanges. `frise` ajoute une bordure en haut et en bas.
- Avant le premier calque : `egal 0..1` retire les grandes taches qui font voir la répétition ; `motif organique` règle `MaterialPattern`.
- `roblox NOM` impose la matière de base proposée.

Une erreur donne sa ligne et ce qui est possible. Un décalage ou un nombre de fils qui ferait une faute au bord est refusé.

## Sans couture : la mesure

`couture` donne, pour chaque image, l'écart moyen (sur 255) entre la dernière et la première colonne, puis entre la dernière et la première ligne (`bord`), le pire entre deux voisines à l'intérieur (`pire_dedans`) et la `moyenne`. Si le bord dépasse le pire de plus d'un dixième, `sans_couture` est faux et le statut est 1.

Cette mesure ne voit pas une petite couture dans une image pleine de joints nets. L'essai vérifie donc aussi que chaque calque redonne la même valeur un tour plus loin.

## Par étapes

Avec `--garde DOSSIER`, le dessin et les bruits de chaque calque restent sur le disque, et `etapes` dit lesquels ont été refaits. Changer `finesse` d'un calque ne refait que lui. Changer une couleur, un relief, une rugosité, une opacité, `force` ou le seuil d'un masque ne refait aucun dessin : seul l'assemblage recommence. Les images sont les mêmes, octet pour octet, que sans `--garde`.

Mesuré sur `combat-paves` en 1024 : 1,15 s sans garde, 0,86 s quand un calque est refait, 0,78 s quand aucun ne l'est. Le reste est l'assemblage et l'écriture des images. Le dossier pèse 109 Mo pour quatre calques : le mettre dans `build/`, jamais dans le jeu. Un fichier abîmé, ou fait par un autre programme, est refait. Les étapes d'une ancienne fiche sont effacées.

## Sans répétition visible : la mesure

De loin, les détails s'effacent et il reste les grandes taches du carreau, qui reviennent en grille. `repetition` mesure les vagues qui tournent d'une à trois fois dans le carreau : `couleur` en pas de L\*a\*b\*, `rugosite` de 0 à 100. `discrete` est vrai jusqu'à 0,8 et 6. Ces limites ont été choisies à l'œil, sur un même plancher égalisé peu à peu : à 2,45 les bandes se voient, à 1,47 elles se devinent, à 0,90 presque plus. Ce n'est pas une norme.

`--sol` dessine le sol et refait la mesure dans l'image vue du dessus (`vue_du_dessus`), sans passer par la fiche. Si une matière n'est pas `discrete`, `ok` est faux et le statut est 1.

| Sol | couleur | rugosité | vue du dessus |
|---|---|---|---|
| simulateur-terre | 0,14 | 1,13 | 1,50 |
| combat-paves | 0,14 | 2,88 | 1,24 |
| tycoon-beton | 0,01 | 0,18 | 0,10 |
| obby-damier | 0,04 | 0,05 | 0,12 |
| course-asphalte | 0,02 | 2,11 | 0,33 |
| mine-roche | 0,06 | 0,37 | 0,82 |
| foret-sousbois | 0,09 | 0,98 | 0,44 |
| bonbon-sucre | 0,26 | 0,62 | 0,91 |
| espace-pont | 0,02 | 1,26 | 0,37 |
| pirate-pont | 0,14 | 0,71 | 0,50 |
| arene-dalles | 0,36 | 0,51 | 1,28 |
| grimoire-cuir | 0,07 | 0,63 | 0,26 |

Avant ce travail, les quatre anciens sols donnaient de 3,26 à 12,68 en clarté seule. Un motif voulu (pois, rayures, dalles) reste un motif : la mesure ne cherche que la grille des carreaux. Vue du dessus, la terre du simulateur garde une trame fine, faible. `motif organique` n'est pas dessiné par `studio/render` : son effet n'est pas mesuré.

## La famille aquarelle

Quatorze matières peintes qui vont ensemble : `aquarelle-mur`, `-enduit`, `-dalles`, `-sable`, `-bois`, `-porte`, `-frise`, `-etoiles`, `-rosaces`, `-cercles`, `-banniere`, `-eau`, `-tuiles`, `-herbe`. Des lavis larges, des bords plus clairs, quelques touches, presque pas de relief. Les dessins des carreaux sont calculés ici, à la règle et au compas.

`--piece DOSSIER aquarelle` en habille une vraie place : arcades, frise, bannières, bassin, jardin. Une autre famille marche si elle a les quatorze mêmes noms. Une couleur de `bruit` tirée entre quatre teintes fait des courbes de niveau ; un lavis se fait avec un calque par teinte et un `masque bruit` large.

`aquarelle-frise` est une bande de 4 studs : poser une pièce de 4 studs de haut. Elle n'est pas faite pour un sol, et `--sol` la dit répétée. Le départ du dessin sur une face est celui de `studio/render`, sans vérification dans Roblox Studio : la bande peut y être décalée en hauteur.

## Une même carrosserie, trois matières

`--carrosserie` pose chaque matière par une `SurfaceAppearance` sur la même forme, enregistre la place, la rouvre, suit chaque numéro jusqu'à son image et compare. `carrosserie.rbxl` est cette place ; ses numéros et sa forme sont locaux, elle sert d'épreuve et non de modèle à publier.

Peinture, rouille, carbone, en 512 :

| Canal | relu, pire écart | moitié de la taille | quart | ce que change son absence |
|---|---|---|---|---|
| ColorMap | 0, 0, 0 | 0,55 / 1,83 / 1,00 | 1,20 / 3,29 / 1,94 | 3,81 / 4,18 / 5,24 |
| NormalMap (degrés) | 0, 0, 0 | 1,33 / 3,77 / 2,83 | 2,29 / 5,85 / 3,75 | 0,30 / 0,15 / 0,55 |
| RoughnessMap | 0, 0, 0 | 0,35 / 1,66 / 0,83 | 0,77 / 3,22 / 1,63 | 0,74 / 0,19 / 0,80 |
| MetalnessMap | 0, 0, 0 | 1,21 / 2,48 / 0 | 2,72 / 5,32 / 0 | 0,47 / 0,21 / 0,32 |

Les écarts sont sur 255, en moyenne. La dernière colonne compare deux dessins entiers, ciel compris. Rien ne se perd dans le fichier ; la perte vient de la réduction des images, et de ce que ces canaux ne savent pas dire : hauteur, vernis, reflet étiré, ombre qui suit la lumière. La réduction est la nôtre, une moyenne : la compression de Roblox n'a pas été mesurée. Le carbone a une image métal à 0, et la retirer change pourtant le dessin : `studio/render` lit 1 quand elle manque. Ce que Roblox lit alors n'est pas vérifié.

## Le poids

`octets` donne chaque fichier, leur somme, et `memoire_au_plus` : quatre octets par pixel et toutes les copies réduites. Roblox ne publie pas sa compression ; c'est donc un plafond, pas une mesure. `telephone` propose la moitié du conseil de Roblox.

| Côté | quatre images, au plus |
|---|---|
| 1024 | 22,4 Mo |
| 512 | 5,6 Mo |
| 256 | 1,4 Mo |

Quatre matières dans un atlas de 1024 : 5,6 Mo chacune au plus, 21,0 Mo en images séparées de même finesse contre 22,4 Mo pour l'atlas. Un atlas réduit le nombre d'images, pas la mémoire, et Roblox charge l'atlas entier dès qu'une de ses matières est vue de près.

## Dans Roblox

Rien n'est envoyé. Une fois les images envoyées par leur auteur : `ColorMap`, `NormalMap`, `RoughnessMap`, `MetalnessMap` d'une `MaterialVariant`, avec `StudsPerTile` égal à `studs`.

Ce que dit la documentation de Roblox, lue par des extraits de recherche le 1er janvier 2027 (le site n'était pas ouvert à cette machine) :

| Sujet | Roblox | Ici |
|---|---|---|
| Formats | PNG, JPG, TGA, BMP ([textures](https://create.roblox.com/docs/art/modeling/texture-specifications)) | PNG |
| Couleur, relief | RVB, 24 bits | pareil |
| Rugosité, métal | un canal, 8 bits | trois canaux égaux |
| Relief | tangent, sens OpenGL ; plat = 127, 127, 255 ([PBR](https://create.roblox.com/docs/art/modeling/surface-appearance)) | pareil |
| Taille | 4096 au plus en général ; conseillé 1024 pour 20 studs, 512 pour 10, 256 pour 5 | 1024 au plus |
| Cartes d'une même matière | lues à la taille de la couleur : garder la même taille | même taille |
| Mémoire | dépend des pixels, pas du fichier ([performances](https://create.roblox.com/docs/projects/performance-optimization/memory)) | `memoire_au_plus` |
| `MaterialVariant` | se répète selon `StudsPerTile`, sur une pièce ou le terrain ([référence](https://create.roblox.com/docs/reference/engine/classes/MaterialVariant)) | `--rbxm` |
| `SurfaceAppearance` | sur un `MeshPart`, selon ses UV ([référence](https://create.roblox.com/docs/reference/engine/classes/SurfaceAppearance)) | `--carrosserie` |
| Un script en jeu | ne peut pas changer les images d'une `MaterialVariant` (`studio api show`) | une matière par état |

Sans envoi, `sans_envoi` propose la matière de base la plus proche et la `Color` à donner à la pièce. Le choix vient du calque principal ; `ecart` est ce qui reste entre les deux couleurs moyennes, sur 255. Le dessin des matières de Roblox n'est pas dans ce dépôt : il n'a pas été comparé.

`perdu` dit ce que Roblox ne garde pas. Un atlas sert aux UV d'un `MeshPart` : une `MaterialVariant` répéterait l'atlas entier.

## Limites

- Aucune image n'a été essayée dans Roblox Studio.
- `meteo NOM FORCE` en tête d'une fiche pose neige, pluie, boue ou usure par-dessus : voir GRAPHE.md.
- Une boule montre une coupure entre ses faces : elle vient de la façon de poser une matière sur une boule, pas des images.
- Même fiche, même programme : mêmes octets. La planche aussi, sauf celle d'une carte graphique.
