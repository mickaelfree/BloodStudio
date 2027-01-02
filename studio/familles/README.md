# Le paquet `familles`

Une famille, c'est une même idée en plusieurs rangs : de la petite voiture au bolide, de la cabane au manoir. Elle s'écrit dans un texte `.famille`, sans code. Le studio en fait des modèles entiers, prêts pour un jeu.

```sh
build/studio familles                                  # l'aide, les formes, une fiche d'exemple
build/studio familles neuve Lampadaire.famille         # écrit la fiche d'exemple, à changer
build/studio familles Lampadaire.famille DOSSIER       # tous les rangs, et deux planches à regarder
build/studio familles Lampadaire.famille DOSSIER --rang 3 --vue dos
build/studio familles Lampadaire.famille --jeu games/NOM   # dans models/ du jeu
build/studio familles vehicules --jeu games/NOM        # voiture, camion, char, avion : cinq rangs chacun
build/studio familles batiments --jeu games/NOM        # maison, tour, boutique, quai
build/studio familles vehicules DOSSIER --seulement Camion --graine 3
```

`planche.png` montre tout à la même échelle, à côté d'un personnage de cinq studs ; sa flèche montre l'avant. `petites.png` montre chacun en 64 pixels, comme dans une boutique : deux rangs doivent s'y distinguer. `--rang 3` en montre un de plus près ; `--vue` prend `devant`, `dos`, `cote`, `dessus`, ou deux angles : `212,18`.

Pour commencer, copier [`modeles/kiosque.famille`](modeles/kiosque.famille) : cinq kiosques à musique, avec presque toutes les formes, et pourquoi chaque ligne est là. Les deux autres fiches du studio sont à côté. Les navires ont leur chantier : [`studio navires`](../navires/README.md), qui partage cet atelier.

## Une fiche

```
famille Lampadaire
  sorte objet                       vehicule, batiment ou objet
  dit un lampadaire ; rue, lumière  une phrase ; puis les mots pour le retrouver
  rangs 3                           de 1 à 12 ; 5 si on ne dit rien
  large 2 a 5                       la taille entière, en studs, du premier au dernier rang
  long 2 a 3
  haut 9 a 15
  noms Petit, Moyen, Grand          un nom par rang
  couleurs #2B4C73 #C7D3DB #FFB229  la coque, les hauts, la marque ; plusieurs lignes : la graine choisit
  varie 3                           la taille change de 3 % au plus avec la graine
  etiquette Lumiere                 un tag Roblox sur le modèle
  reglage Force 10 a 30             un attribut du modèle, du premier au dernier rang

  rond   Mat      large 14 haut 86 sur 5 couleur coque
  bloc   Bras     large 90 long 12 haut 3 sur 88 couleur coque rang 2 a 3
  boule  Globes   large 1.4s sur 78 droite 38 deux couleur lueur rang 2 a 3
  point  Lumiere  sur 92
```

Les explications à droite sont pour vous : dans une vraie fiche, une remarque tient sur sa ligne, après `#`. `--graine 1` prend la première ligne `couleurs`, `--graine 2` la deuxième, et ainsi de suite en boucle.

Une ligne par forme : sa sorte, son nom **en un mot**, puis ses mots, dans n'importe quel ordre. À chaque rang, une forme au moins a `couleur coque` : c'est elle qui tient les autres.

### Les nombres

- Un nombre seul est **en centièmes de l'objet** : `large` et `droite` de sa largeur, `long` et `devant` de sa longueur, `haut` et `sur` de sa hauteur. `large 50` sur un objet de 8 studs fait 4 studs.
- `7s`, collé, est **en studs**. Pour ce que touche un corps, qui ne grandit pas : une porte, une marche, une rampe, une chaise.
- `20 a 35` va du premier au dernier rang **où cette ligne existe** : avec `rang 3 a 5`, c'est 20 au rang 3 et 35 au rang 5.
- **Ce qui se touche s'écrit dans la même unité.** Un plancher à `sur 3s` et des marches de `haut 20` se séparent dès que l'objet grandit.
- `sur` est le **pied** de la forme, du sol vers le haut. `devant` et `droite` sont son **centre**, depuis le milieu de l'objet : le bord avant est à `devant 50`. Un nombre négatif va derrière, ou à gauche.
- **Un rang entre deux** tombe à pas égaux : `large 7 a 23` sur cinq rangs fait 7, 11, 15, 19, 23. La planche écrit la taille sous chaque modèle.
- On peut dépasser : `droite 74` met une aile hors de la taille dite. Rien ne l'interdit, et la planche écrit toujours la taille de la fiche.
- `penche` et `tourne` tournent une forme **autour de son milieu** : `sur` et `devant` se comptent avant de tourner. Pour un cône couché, prendre `tuyau` avec `serre`, sans `penche`.

### Les formes

| Forme | Ce que c'est | Ses mots à elle |
| --- | --- | --- |
| `bloc` | une boîte aux arêtes usées | `serre` `arete` |
| `toit` | deux pans ; son faîte va d'avant en arrière, `vers large` d'un côté à l'autre | |
| `pente` | un coin qui monte vers l'arrière ; `dos` : vers l'avant | `dos` |
| `rond` | un cylindre debout ; `serre 0` : un cône ; `cotes 8` : huit pans, dont un regarde l'avant. `cotes 8 serre 0` : le toit d'un kiosque | `serre` `cotes` |
| `tuyau` | un cylindre couché, d'avant en arrière ; `vers large` : de côté. `haut` est son épaisseur. `serre 0` : pointu devant, un nez ; `serre 30 dos` : plus mince derrière, une queue | `serre` `dos` |
| `boule` | une boule : `large` suffit ; un œuf si `long` ou `haut` en disent autrement | |
| `profil` | vue de côté, d'une épaisseur `large` : `points 50,0 50,40 -50,40 -50,0` (l'avant, la hauteur) | `points` `serre` `arete` |
| `plan` | vue de dessus, d'une épaisseur `haut` : `points 0,50 50,-50 -50,-50` (la droite, l'avant) | `points` |
| `roue` | tourne quand on roule ; `haut` est sa hauteur, `large` son épaisseur ; `fixe` : ne tourne pas | `fixe` |
| `canon` | une tourelle qui vise et tire ; `large` est sa taille, `tubes 1` à `3`, `arc 360` ce qu'elle balaie, `petit` : une tourelle simple, sans trappe ni détail, `dos` : regarde l'arrière. **Pas de `couleur`** : elle prend celle des hauts | `tubes` `arc` `petit` `dos` |
| `murs` | quatre murs creux où l'on entre ; `porte 5 8` : un trou devant, sa largeur et sa hauteur en studs ; `epais 1s` | `porte` `epais` |
| `fenetres` | des vitres posées sur une boîte ou des `murs` : lui donner la même taille et la même place. `colonnes 3 etages 2 vitre 3 4`, la vitre en studs ; `face avant`, `arriere`, `cotes` ou `tout` ; `porte 7 9` : laisse la place d'une porte ; `petit` : sans appui | `colonnes` `etages` `vitre` `face` `porte` `petit` |
| `marches` | un escalier, d'un stud au plus par marche, qui monte vers l'arrière ; `dos` : vers l'avant ; `tourne 90` : vers la gauche | `dos` |
| `barriere` | des poteaux et une main courante autour d'un rectangle ; `ouvert avant` : un côté en moins ; `ecart 4s` entre deux poteaux, `epais 0.3s` | `ouvert` `ecart` `epais` |
| `creneaux` | pareil, en créneaux | `ouvert` `ecart` `epais` |
| `point` | un endroit nommé pour le jeu, une `Attachment` ; `regarde avant`, `haut` ou `arriere` | `regarde` |

`serre 80` : le haut a 80 % du bas ; `serre 120` : il s'évase. `arete 0.3s` : de combien l'arête est usée.

### Les mots de presque toutes

| Mots | Sens |
| --- | --- |
| `large` `long` `haut` | la taille : de côté, d'avant en arrière, debout |
| `sur` `devant` `droite` | où, comme dit plus haut |
| `rang 3`, `rang 3 a 5` | seulement à ces rangs |
| `deux` | la même de l'autre côté, en miroir ; il lui faut un `droite` |
| `fois 4 pas 12 vers large` | une rangée de 4, tous les 12 centièmes, **centrée** sur `devant` et `droite` ; `vers long` si on ne dit rien ; `vers haut` part de `sur` et monte. Sans `fois`, `vers` ne sert qu'à `toit` et `tuyau` |
| `cercle 8 rayon 40` | huit en rond ; le rayon est en centièmes de la largeur. La première est devant, chacune regarde dehors. `depart 22.5` tourne le tout ; `ouvert avant` laisse l'entrée libre |
| `penche 20`, `tourne 45` | en degrés : l'avant monte, l'avant tourne à droite |
| `couleur` | voir plus bas |
| `parfois 50`, `sauf NOM` | une fois sur deux selon la graine ; seulement si l'autre n'est pas là |
| `traverse` | n'arrête personne, on passe au travers : pour ce qui est petit, ou trop haut pour qu'un corps le touche |

Un mot qui ne ferait rien sur une forme est refusé, avec les formes où il va.

**Couleurs.** `coque` `hauts` `marque` prennent la couleur d'équipe, `ton` est plus sombre que les hauts et change avec eux. Les autres restent : `gris noir blanc verre bois brun fer argent or lueur rouge orange jaune vert bleu violet`, ou `#2B4C73`. `lueur` brille. `verre` est un bleu sombre : **on ne voit pas au travers**. Sans `couleur`, une forme a celle des hauts.

### Quatre exemples qui épargnent des essais

```
# Quatre poteaux aux coins : deux l'un derrière l'autre, puis leur miroir.
rond    Poteau  large 1s haut 9s sur 1s droite 40 fois 2 pas 80 deux couleur bois

# Une estrade de 2 studs, un escalier qui la touche : long au moins égal à haut, et
# devant = le bord (43, la moitié de 86) plus la moitié de long. Ici l'objet a 20 studs
# de long : 3s en font 15 centièmes, donc 43 + 7.5, moins un peu pour se toucher.
bloc    Estrade large 86 long 86 haut 2s couleur coque
marches Perron  large 6s long 3s haut 2s devant 50 couleur ton

# Une pièce où l'on entre : un sol mince, des murs, un toit, et deux points pour le jeu.
bloc    Sol     large 100 long 100 haut 0.6s couleur gris
murs    Murs    large 84 long 78 haut 10s sur 0.5s porte 5 8 couleur coque
toit    Toit    large 100 long 96 haut 5s sur 10.2s vers large couleur hauts
point   Porte   sur 0.6s devant 39 regarde avant
point   Interieur sur 0.6s

# Une coque longue, d'un trait : le nez, le corps, la queue. Même `haut`, même `sur` ;
# les longueurs se suivent : 25 + 50 + 25, aux centres 37, 0 et -37.
tuyau   Coque   long 50 haut 60 sur 10 couleur coque
tuyau   Nez     long 25 haut 60 sur 10 devant 37 serre 10 couleur marque
tuyau   Queue   long 25 haut 60 sur 10 devant -37 serre 40 dos couleur hauts
```

Un nez rond est une `boule` : la faire un peu plus mince que le tuyau, ou cacher le joint sous un `tuyau` court et plus épais, sinon les deux se mêlent en dents de scie.

Ce que la planche demande à chaque essai : rien ne flotte, rien ne perce le toit, et `petites.png` se lit sans plisser les yeux. Un rang se reconnaît à une forme de plus (un étage, une tour, une aile), pas à une taille.

## Ce que chaque modèle a

- L'avant vers −Z, le pivot au sol, au milieu. La pièce principale s'appelle `Coque`, ou `Corps` pour un bâtiment.
- Les pièces qui prennent une couleur d'équipe portent l'attribut `Camp` (1, 2 ou 3), comme les navires : le jeu les repeint pour chaque équipe sans refaire le modèle.
- Des boîtes de collision simples. `murs` laisse une vraie porte : on entre. Les étages au-dessus sont fermés.
- `NOMLoin` : ses grands volumes, sans collision, pour l'horizon. Un modèle à part : c'est à vous de le poser au loin, rien ne l'échange tout seul.
- Le nom du fichier est celui de la famille, puis le rang : `SousMarin` donne `Sousmarin1`.
- Les `point` de la fiche, en `Attachment` : `Place`, `Porte`, `Interieur`, `Phare1`… Ce sont des endroits, et `regarde` leur direction : un script du jeu y met une lampe, une fumée, un vendeur. Seul, un `point` ne fait rien.

### Un véhicule

```sh
build/studio game FICHE games/NOM                # un jeu, si on n'en a pas : `build/studio game` montre la fiche
build/studio familles SousMarins.famille --jeu games/NOM
build/studio add games/NOM vehicule              # le kit qui le fait conduire ; sans lui, un décor
```

| La fiche écrit | Le jeu a |
| --- | --- |
| `etiquette Conduire` et `point Place` | il se conduit. `Place` est sous les pieds du conducteur, qui est assis : compter 4 studs au-dessus. Dans une forme pleine, on ne le voit pas, et il conduit quand même |
| `roue Roue …` | elle tourne quand il roule |
| `canon Tourelle …` | sa tourelle suit ce que regarde le joueur, et tire |
| `reglage NOM 40 a 90` | un réglage, du premier au dernier rang. Sans lui, celui du kit : |

| Réglage | Ce que c'est | Sans rien dire | Ordinaire |
| --- | --- | --- | --- |
| `Speed`, `Back` | au plus vite, en avant et en arrière, en studs par seconde (on court à 16) | 55, 18 | 30 à 130 |
| `Power`, `Brake`, `Coast` | ce qu'il gagne en une seconde, ce qu'il perd en freinant, et sans rien toucher | 32, 75, 22 | 15 à 80 |
| `Turn` | degrés par seconde | 110 | 45 à 110 |
| `Spot` | 1 : il tourne sur place, comme un char | 0 | |
| `Climb` | la plus haute marche qu'il passe, en studs | 1.2 | |
| `Fly` | il quitte le sol à cette vitesse ; 0 : jamais | 0 | 4 à 60 |
| `Lift`, `Ceiling` | sa montée en studs par seconde, et sa hauteur au plus | 24, 260 | 8 à 30 |
| `Damage`, `Radius` | la vie ôtée par un coup, et à combien de studs de l'impact | 45, 9 | |
| `Reload`, `Range` | secondes entre deux coups, portée en studs | 2, 500 | |

**Un sous-marin, un ballon, une soucoupe** se conduisent (cinq sous-marins joués ainsi) comme un avion lent : `reglage Fly 4`, `reglage Lift 10`. Avancer monte, ne rien toucher tient la hauteur, reculer descend. Il ne passe pas sous le sol : il lui faut une carte où l'eau a un fond.

La commande dit quand `Place` manque à un rang, quand le kit ne lit pas un `reglage`, et quand le jeu n'a pas le kit.

Comme tout modèle entier, sa forme ne se voit dans le vrai Roblox qu'une fois ses maillages envoyés sur votre compte : `build/studio envoi games/NOM` montre ce qui partirait, et n'envoie rien tout seul. Ici et dans le simulateur, il n'y a rien à envoyer.

## Limites

- Un avion vole comme un jouet : il monte, tient sa hauteur, descend, se pose. Ni tonneau, ni décrochage.
- Le dernier étage d'une tour ou d'une maison ne se visite pas. Pour des maisons à étages où l'on monte, [`studio objets`](../objets/README.md) en fait, en blocs.
- Au plus quarante boîtes de collision par modèle : au-delà, les plus petites sont laissées, et la commande le dit. Mettre `traverse` sur ce qui ne compte pas.
- Au plus 4 000 triangles et 18 pièces par modèle, c'est ce que tiennent les fiches du studio : `build/studio maillage JEU` les compte. Trop de triangles : moins de `boule`, de `rond` et de `fois`.
- Pas d'hélice qui tourne, pas d'anneau creux couché, pas de forme qui roule sur le côté (une queue en X), pas de tir vers l'avant sans tourelle.
- La planche est un dessin sans peinture, refait à chaque fois : copier une vue avant d'en demander une autre ; `build/studio model JEU NOM` montre le modèle peint.

## Dans le code

`ouvrage` est une chose en train de se faire, `texte` ce que toutes écrivent pareil, `canons` leurs canons, `atelier` les planches et l'écriture dans un jeu : navires et familles s'en servent. `fiche` lit un `.famille`, `batir` en fait les rangs. La recherche de deux silhouettes pareilles est `Parc`, dans `studio/armes`.

`cd studio && blood test familles familles_cli` : les quarante-cinq modèles dans un jeu, mêmes octets deux fois, 4 000 triangles et 18 pièces au plus, aucun ne ressemble à un autre à 90 % ; les quinze véhicules à roues ou à chenilles conduits par le kit, les cinq avions qui décollent et se posent, les cinq chars qui touchent leur cible et elle seule, les treize salles où l'on entre, les cinq quais où l'on marche, les cinq estrades où l'on monte ; chaque modèle dessiné avec huit graines, de près et de loin.
