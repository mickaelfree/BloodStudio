# Une matière depuis un graphe, une photo ou quelques couleurs

Un `.graphe` est un texte : chaque ligne nomme un nœud, qui lit ceux du dessus. Un nœud fait un dessin ou change une image. La dernière ligne dit quels nœuds deviennent les quatre images de Roblox. Une `.texture` empile des calques ; un `.graphe` va plus loin : il peut déformer, éroder, faire couler, mélanger par masque.

```
matiere Enduit fendu
studs 8
ombre 0.4
egal 0.8
reglage usure 0.35 0 1                       # $usure, entre 0 et 1

brique = briques colonnes=4 rangs=10 joint=0.09
rouge = colorie brique.teinte couleurs=#8d4a35,#a85c40
tache = bruit finesse=5 octaves=4
plaque = seuil tache a=$usure doux=0.03
couleur = melange rouge #d9c7a8 plaque       # a, b, masque
hauteur = melange brique 0.9 plaque

sortie couleur=couleur hauteur=hauteur relief=0.2 rugosite=0.9 metal=0
```

```
studio texture enduit DOSSIER                        comme une .texture ; --atlas, --sol, --piece, --rbxm marchent
studio texture enduit DOSSIER --avec usure=0.8       change un reglage sans toucher au fichier
studio texture pierre DOSSIER --meteo neige=0.5,boue=0.2
studio texture --photo mur.jpg DOSSIER --studs 6     les images, et mur.graphe à changer
studio texture --proche mur.jpg DOSSIER              cinq matières proches, la meilleure recolorée
studio texture --famille nuit DOSSIER #3b2a5c #d9735b #f2c27b
studio texture --piece DOSSIER DOSSIER/nuit          la pièce à arcades dans cette famille
studio texture --regard DOSSIER FICHE…               boule, mur et sol, de près et de loin
```

`--photo`, `--proche` et `--famille` ne remplacent jamais un `.graphe` ou une photo qui a changé : la commande le dit et n'écrit rien. `studio texture DOSSIER/mur.graphe DOSSIER --taille 256` refait ses images sans y toucher.

## Écrire un graphe

- En tête, les mots d'une `.texture` : `matiere`, `taille`, `studs`, `graine`, `ombre`, `egal`, `motif`, `roblox`, `meteo`.
- `nom = operation entrées… réglage=valeur…`. Une entrée est un nœud (`brique`), une de ses sorties (`brique.masque`), un nombre ou une couleur. Chaque nœud accepte `graine=`.
- Une valeur peut être `$usure`, ou une somme de produits : `$usure*0.5+0.1`.
- Longueurs en studs, le reste de 0 à 1 : changer `taille` garde le dessin.
- Sorties d'un motif : `forme` (la première, sans la nommer), `masque` (0 dans le joint), `teinte` (un tirage par case), `lumiere`, `poli`, `cases` (le numéro, pour `hasard`), et `x`, `y` dans la case pour les motifs propres au graphe.
- `sortie` : `couleur`, `hauteur` avec `relief` en studs, `rugosite`, `metal`.
- `studio texture --list` donne chaque opération, ses entrées, ses réglages, leurs limites et ses sorties. Une erreur dit sa ligne et ce qui est possible.

| Famille | Opérations |
|---|---|
| Les 14 calques | `bruit briques planches pierre herbe neige metal tissu bonbon pepites pois mousse pinceau carreaux` |
| Motifs | `cellules fissures hexagones chevrons panier ecailles damier rayures cercles truchet grille cretes semis` |
| Couleur et valeurs | `uni colorie melange niveaux seuil inverse marches normalise ajuste gris hasard accorde egalise` |
| Relief | `recouvre biseau aretes creux ombre contour pente usure salete` |
| Image | `flou flou_sens nettete deforme coule coulures dilate erode deplace tourne repete miroir raccord` |
| Lire | `matiere NOM`, `photo FICHIER`, `image FICHIER` |

`melange` : `mode=normal|multiplie|ajoute|soustrait|ecran|incruste|clair|sombre|difference|divise`. `rayures profil=1` est un dégradé qui va et revient ; `profil=3` retombe d'un coup.

Un nœud que personne ne lit n'est pas calculé, et chaque image est oubliée après son dernier lecteur. Mesuré sur `enduit`, 16 nœuds : 0,09 s en 256, 0,37 s en 512, 1,6 s en 1024. `--garde` ne sert pas ici : un graphe se refait en entier.

## À la souris, au clavier, par commande

Dans la fenêtre : Plus, Matières (voir `studio/desk/README.md`). Chaque geste y est une ligne de cette commande, avec la même réponse ; l'outil MCP `graph` lance la même.

```sh
studio texture graphe games/NOM/textures/mur.graphe --neuf enduit --write      # commencer ; « vide » : une feuille simple
studio texture graphe FICHE                                                    # ses nœuds, places, fils, fautes
studio texture graphe FICHE --do 'relier grain.masque mur.b' --do 'regler mur force 0.5' --write
studio texture graphe --gestes ; studio texture graphe --sortes voronoi        # les gestes ; les sortes de nœuds
studio texture graphe FICHE --temps                                            # ce que cela coûte ici
```

- Sans `--write`, rien n'est écrit : la réponse donne les lignes d'avant et d'après. `--at REVISION` refuse (`CONFLICT`) si le fichier a changé.
- Seules les lignes concernées changent ; remarques et ordre restent. Ce que le fabricant refuserait n'est pas écrit, sauf dans un fichier déjà fautif, pour pouvoir le corriger.
- Une photo du jeu : `ajouter photo ../images/ecorce.png`, puis `regler photo fichier ../images/mousse.png` pour en lire une autre.
- Une matière que le jeu a déjà, même reçu de Roblox : `studio texture jeu JEU` les liste, `studio texture jeu JEU graphe "Parquet ciré" --write` en fait un graphe. Son image est reprise telle quelle ; le relief est refait depuis la couleur.
- Le graphe se pose sur un objet par son nom : `material Brick mur` dans une carte, ou `studio change JEU set ID Material mur` (`studio/contenus/README.md`).
- Places, groupes et commentaires sont des remarques à la fin du fichier : `studio/noeuds/README.md`.
- Tout passe par le journal du jeu : `studio undo` rend les mêmes octets.

## Une photo

La lumière est la part de l'image qui change lentement d'un bord à l'autre : une surface du troisième degré, retirée en logarithme. Le raccord recouvre les deux bords, puis coupe là où ils se ressemblent le plus ; le chemin se referme sur lui-même. Le relief et la rugosité sont **devinés**, et la réponse le dit dans `devine`.

Mesuré sur des photos fabriquées ici, à partir de matières dont le vrai relief est connu (autre cadrage, pente ombrée, coin trop clair) :

| Mesure | Résultat |
|---|---|
| Lumière inégale : erreur moyenne avant, après | plus de 15 %, moins de 3,5 % |
| Relief deviné depuis la couleur et le vrai : corrélation, 8 matières | 0,95 0,80 0,81 0,86 0,73 0,75 0,79, et **0,07** |
| Retrouver la matière parmi les 86 : première, dans les trois premières | 61, 78 |

Le 0,07 est `arene-dalles`, où la couleur ne suit pas le relief : c'est le risque de toute photo. **Aucune vraie photo d'appareil n'a été essayée**, cette machine n'en avait pas. Une ombre nette reste dans la couleur.

`--proche` compare les couleurs, la part des détails à cinq finesses, le sens des lignes et la part du sombre. `ecart_apres` est mesuré sur la matière écrite : `couleur` en pas de L\*a\*b\*, `dessin` de 0, pareil, à 1, autre chose. La taille réelle de l'image n'est pas connue.

## Une famille

Vingt rôles, chacun avec son graphe : les quatorze de `--piece`, puis `briques`, `roche`, `terre`, `metal`, `tissu`, `paves`. Chaque couleur du modèle prend la teinte de la couleur la plus proche de la palette, et garde sa clarté en grande partie ; un gris reste plus gris. `ecart_palette` donne ce qui reste. Sur deux palettes de l'épreuve : 10 au plus. Une herbe sans vert dans la palette change de teinte : c'est voulu.

## La météo

`neige`, `pluie`, `boue`, `usure`, de 0 à 1, par-dessus n'importe quelle fiche, et dans l'ordre donné. La neige et la boue prennent d'abord les creux ; la pluie fonce, rend lisse et laisse des flaques ; l'usure pâlit les bords et salit les creux. Une ligne `meteo neige 0.5` en tête d'une fiche fait pareil. Un script de Roblox ne change pas les images d'une `MaterialVariant` en jeu : faire une matière par temps.

## Le coût

`a_distance` donne, pour un écran de 1080 lignes et un téléphone de 720, le côté encore vu en entier à 5, 15, 40 et 100 studs, avec sa mémoire, et la distance où l'image entière cesse d'être utile. C'est un calcul, face au mur, avec l'angle habituel de la caméra (70°). `reduite` donne ce que chaque image perd à la moitié de sa taille, sur 255 : proche de 0, l'envoyer deux fois plus petite ne se verra pas.

## Les cinquante graphes

Regardés un par un sur une boule, un mur et un sol, de près et de loin (`--regard`). Tous sans couture en 256. `discrete` est faux pour dix-huit : rayures, damiers, portes et panneaux se répètent exprès ; `enduit`, `rouille`, `lave` et `roche-moussue` montrent leur grille sur un grand sol, les mettre sur un mur.

`ardoise asphalte-use bambou beton-fissure bois-brule briques-vieilles caillebotis camouflage carrelage-metro chaume chevrons circuit cristal cuivre-patine dallage damier-marbre eau ecailles-dragon ecailles-toit ecorce enduit etoiles rosaces cercles feuilles-mortes frise galets glace gravier hexagones lave marbre matelasse moquette osier panneau-vaisseau parquet pelouse porte roche roche-moussue rouille sable stuc terrazzo terre-seche tole tricot antiderapant banniere`

## Ce que fait l'original, et ici

Material Maker (MIT, révision notée dans `references/projets.blood`). Son dépôt a été refusé à cette session : la liste vient des noms de nœuds déjà relevés et de son usage connu. Aucun code n'en a été lu ni copié, et une opération récente peut manquer au tableau.

| Ce qu'il sait faire | Utile à Roblox | Ici | Preuve |
|---|---|---|---|
| Graphe de nœuds, réglages exposés | oui | `.graphe`, `reglage`, `--avec` | `graph_tests` : erreurs, réglages |
| Bruits : Perlin, FBM, Voronoï, crêtes | oui | `bruit cellules cretes` | un tour plus loin, même valeur |
| Motifs : briques, tuiles, tissage, truchet, semis, rayures | oui | 27 motifs | pareil |
| Fissures, usure, saleté, coulures | oui | `fissures usure salete coulures` | planches |
| Transformer, déformer, flouter, dilater, biseau, occlusion, courbure | oui | 36 filtres | chaque opération et chaque sortie essayées |
| Mélanges et masques, dégradés de couleur | oui | `melange` (10 modes), `colorie` | pareil |
| Rendre une image raccordable | oui | `raccord`, `photo` | la couture est vue avant, absente après |
| Ôter la lumière, deviner le relief (Substance Sampler) | oui | `photo` | tableau plus haut |
| Graphes dans un graphe | oui | `matiere NOM`, cinq niveaux | `roche-moussue`, boucle refusée |
| Images couleur, relief, rugosité, métal | oui | les quatre | couture mesurée, place relue |
| Nœud écrit en GLSL | non : il faut une carte graphique, et le résultat change avec elle | non fait | |
| Hauteur vraie, vernis, transmission, étirement des reflets | non : Roblox n'a pas ces images | non fait | |
| Lumière émise | en partie : hors des quatre images demandées | **manque** | |
| Rotation libre d'une image | oui, mais elle ouvre une couture | quarts de tour ; `rayures` en biais | |
| Peindre sur un modèle 3D | oui | ailleurs : `studio/paint` | |
| Formes 3D, SDF, lancer de rayons | non : ce sont des images plates qui sont envoyées | non fait | |
| Écran pour relier les nœuds à la souris | oui | la page Matières de `studio desk`, et `studio texture graphe --do` | `desk/stuff_tests`, `nodes_tests` |
| Animation de texture | non : une `MaterialVariant` ne bouge pas | non fait | |

## Ce qui alourdit un jeu

```sh
studio texture jeu JEU [--json] [--tout]                 # les matières et images, les plus lourdes d'abord, les doubles, ce qui manque
studio texture jeu JEU reduire 5001 --cote 256 --write   # un numéro de Roblox, ou images/affiche.png ; sans --cote : ce qui suffit sur un téléphone
studio texture jeu JEU doublons --write                  # jeu reçu : les images pareilles, à l'octet, prennent le même numéro
```

- Lus : `MaterialVariant`, `SurfaceAppearance`, `Texture`, `Decal`, et toute autre image (écran, ciel, peau d'un `MeshPart`). La même image collée dix fois est une ligne.
- La mémoire est le plus que cela peut coûter : 4 octets par point, et les copies plus petites. Roblox ne dit pas ce qu'il fait vraiment. Rien n'a été mesuré sur un téléphone.
- « Assez sur un téléphone » est notre choix : 512 pixels au-dessus de 15 studs, 256 au-dessus de 7,5, 128 en dessous.
- Dans un jeu reçu, l'image réduite va dans `images/`, et `changes/` la nomme : `rbxassetid://image/roche-256?sinon=5004`. Roblox garde 5004 jusqu'à ce que `studio envoi` donne le nouveau numéro : le gain n'existe en ligne qu'après l'envoi.
- Une image de Roblox se voit une fois téléchargée par `studio assets JEU`, avec la clé du propriétaire. Deux images presque pareilles ne sont pas dites doubles.

## Limites

- Rien n'a été essayé dans Roblox Studio.
- `sans_couture` compare le bord au plus fort trait du dedans. Quand un joint tombe exactement sur le bord, il peut être le plus fort de tous : la mesure dit alors faux à tort, surtout sous 256 pixels (`panneau-vaisseau` en 128).
- `dilate` et `erode` élargissent en carré.
