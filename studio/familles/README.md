# Le paquet `familles`

Une famille, c'est une même idée en plusieurs rangs : de la petite voiture au bolide, de la cabane au manoir. Elle s'écrit dans un texte `.famille`, sans code. Le studio en fait des modèles entiers, prêts pour un jeu.

```sh
build/studio familles                                  # l'aide, les formes, une fiche d'exemple
build/studio familles vehicules games/NOM/build/v      # voiture, camion, char, avion : cinq rangs chacun
build/studio familles batiments --jeu games/NOM        # maison, tour, boutique, quai, dans models/ du jeu
build/studio familles vehicules DOSSIER --seulement Camion --graine 3
build/studio familles neuve Lampadaire.famille         # la fiche d'exemple, à changer
build/studio familles Lampadaire.famille DOSSIER
```

`planche.png` montre tout à la même échelle, à côté d'un personnage de cinq studs. `petites.png` montre chacun en 64 pixels, comme dans une boutique : deux rangs doivent s'y distinguer.

Les deux fiches du studio sont dans [`modeles/`](modeles/) : les copier est la meilleure façon de commencer. Les navires, eux, ont leur chantier : [`studio navires`](../navires/README.md), qui partage cet atelier.

## Une fiche

```
famille Lampadaire
  sorte objet                       vehicule, batiment ou objet
  dit un lampadaire ; rue, lumière  une phrase ; puis les mots pour le retrouver
  rangs 3                           de 1 à 12
  large 2 a 5                       en studs, du premier au dernier rang
  long 2 a 3
  haut 9 a 15
  noms Petit, Moyen, Grand          un nom par rang
  couleurs #2B4C73 #C7D3DB #FFB229  la coque, les hauts, la marque ; plusieurs lignes : la graine choisit
  varie 3                           la taille change de 3 % au plus avec la graine

  rond   Mat      large 14 haut 86 sur 5 couleur coque
  bloc   Bras     large 90 long 12 haut 3 sur 88 couleur coque rang 2 a 3
  boule  Globes   large 1.4s long 1.4s haut 1.4s sur 78 droite 38 deux couleur lueur rang 2 a 3
  point  Lumiere  sur 92
```

Une ligne par forme : sa sorte, son nom, puis ses mots. Un nombre est **en centièmes de l'objet** ; `7s` est **en studs** ; `20 a 35` va **du premier au dernier rang**.

| Mots | Sens |
| --- | --- |
| `large` `long` `haut` | la taille : de côté, d'avant en arrière, debout |
| `sur` `devant` `droite` | où : la hauteur de son pied, son centre vers l'avant, vers la droite |
| `rang 3`, `rang 3 a 5` | seulement à ces rangs |
| `deux` | la même de l'autre côté |
| `fois 4 pas 12 vers long` | répétée, tous les 12 centièmes ; `vers large`, `vers haut` |
| `penche 20`, `tourne 45` | en degrés : l'avant monte, l'avant tourne à droite |
| `serre 80` | le haut a 80 % du bas |
| `couleur` | `coque` `hauts` `marque` prennent la couleur d'équipe ; `gris` est un ton des hauts ; `noir verre bois brun blanc fer orange lueur` ou `#2B4C73` restent |
| `parfois 50`, `sauf NOM` | une fois sur deux selon la graine ; seulement si l'autre n'est pas là |
| `traverse` | n'arrête personne |

Les formes : `bloc toit pente rond tuyau boule profil plan roue canon murs fenetres marches barriere creneaux point`. `build/studio familles` dit ce que fait chacune. À chaque rang, une forme au moins a `couleur coque` : c'est elle qui tient les autres.

Une faute est dite avec sa ligne et les mots possibles ; toutes les fautes d'un coup.

## Ce que chaque modèle a

- L'avant vers −Z, le pivot au sol, au milieu. La pièce principale s'appelle `Coque`, ou `Corps` pour un bâtiment.
- Les pièces qui prennent une couleur d'équipe portent l'attribut `Camp` (1, 2 ou 3), comme les navires et pour la même raison.
- Des boîtes de collision simples. `murs` laisse une vraie porte : on entre. Les étages au-dessus sont fermés.
- `NOMLoin` : ses grands volumes, sans collision, pour l'horizon.
- Les `point` de la fiche, en `Attachment` : `Place`, `Porte`, `Interieur`, `Phare1`…
- Un véhicule porte l'étiquette `Conduire` et une `Place` : avec le kit [`vehicule`](../../kits/vehicule/README.md), il se conduit tout de suite, et ses `Roue1`… tournent. Un char a les mêmes `Tourelle1`, `Arc`, `Cap` et `Bouche1` qu'un navire ; aucun kit ne le fait encore tirer sur terre.

Comme tout modèle entier, sa forme ne se voit dans le vrai Roblox qu'après `studio envoi`.

## Limites

- Un avion roule : le kit `vehicule` ne vole pas.
- Le dernier étage d'une tour ou d'une maison ne se visite pas. Pour des maisons à étages où l'on monte, [`studio objets`](../objets/README.md) en fait, en blocs.
- Au plus quarante boîtes de collision : au-delà, les plus petites sont laissées.
- La planche est un dessin sans peinture ; `build/studio model JEU NOM` montre le modèle peint.

## Dans le code

`ouvrage` est une chose en train de se faire, `texte` ce que toutes écrivent pareil, `canons` leurs canons, `atelier` les planches et l'écriture dans un jeu : navires et familles s'en servent. `fiche` lit un `.famille`, `batir` en fait les rangs. La recherche de deux silhouettes pareilles est `Parc`, dans `studio/armes`.

`cd studio && blood test familles familles_cli` : les quarante modèles dans un jeu, mêmes octets deux fois, 4 000 triangles et 18 pièces au plus, aucun ne ressemble à un autre à 90 % ; les vingt véhicules conduits par le kit, les treize salles où l'on entre, les cinq quais où l'on marche ; chaque modèle dessiné avec huit graines, de près et de loin.
