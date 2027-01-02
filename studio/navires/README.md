# Le paquet `navires`

Des navires entiers et originaux, un par un ou par dizaines, depuis une fiche ou depuis le dessin de leur côté. Tout est fait par des règles : la même demande redonne les mêmes octets. Chacun suit le contrat du kit naval sans rien à ajouter.

```sh
studio navires                                l'aide et deux fiches d'exemple
studio navires mots                           les genres, les thèmes, et ce que chacun accepte
studio navires FICHE.navires DOSSIER          un navire, plusieurs, ou des dizaines
studio navires FICHE.navires --jeu games/NOM  chaque navire dans models/ du jeu, avec sa forme de loin
studio navires PROFIL.png DOSSIER             un navire depuis un dessin
```

Exemples : [`exemples/flotte.navires`](exemples/flotte.navires) (dix rangs, quatre lignes), [`exemples/rapide.navires`](exemples/rapide.navires).

## Une fiche

```
navire Le Rapide                 un navire choisi mot par mot ; seul « genre » est obligatoire
  genre vedette                  barque voilier peche vedette patrouille guerre cargo pirate sousmarin
  longueur 30                    en studs, de la proue à la poupe
  rang 4 sur 10                  plus le rang est haut, plus il est long et armé
  tourelles 2
  cheminees 0
  cabine avant                   avant, milieu, arriere
  couleurs #2B4C73 #C7D3DB #FFB229   la coque, les hauts, la marque
  theme moderne                  moderne jouet pirate futuriste
  graine 12                      une autre graine, un autre navire

serie Flotte                     une flotte
  genres vedette guerre pirate   sans cette ligne : de la barque au cuirassé
  themes moderne pirate
  rangs 10
  nombre 60                      sans cette ligne : genres x thèmes x rangs
  graine 7
  ressemblance 90
```

Ce qui n'est pas dit est choisi par la graine. Un mot inconnu est refusé avec sa ligne et les mots possibles.

Dans une série, chaque côté est comparé à tous les autres, entier puis au-dessus du pont. À 90 % de ressemblance, le navire est refait avec une autre graine ; `serie.json` donne pour chacun le plus proche et le chiffre. Cela compare les navires entre eux, pas à ceux d'autres jeux.

## Depuis un dessin

Le côté entier, sur un fond uni ou transparent, l'avant à droite (`--retourne` sinon), le bas du dessin à la ligne d'eau. Le nom du fichier donne le genre (`cargo-rouge.png`), sinon `--genre cargo` ; sans les deux, il est deviné et c'est dit. `--longueur 60` en studs.

La ligne du pont donne la coque ; ce qui se dresse devient maisons, cheminées, mâts et voiles, chacun avec sa couleur ; un canon dessiné devient un vrai canon qui tourne. Sans canon dessiné, le chantier en pose un où le pont est libre. Le programme dit ce qu'il a lu et combien son côté recouvre le dessin.

Limites : les largeurs viennent du genre, car un profil ne les montre pas. Une dunette très haute à un seul bout se lit comme une maison. Un sous-marin se fait par sa fiche. Une photo ou un fond à motifs est refusé ou mal lu.

## Ce qui sort

| Fichier | Pour quoi |
| --- | --- |
| `planche.png` | à regarder d'abord : chaque navire, son nom, son genre, son rang, sa longueur ; avec `--planche`, tous à la même échelle à côté d'un personnage |
| `models/NOM.sculta` | le navire, en texte lisible, à retoucher à la main |
| `models/NOMLoin.sculta` | le même vu de loin : trois pièces, sans collision |
| `serie.json` | genre, rang, longueur, tourelles, le plus proche et sa ressemblance |

Avec `--jeu`, les textes vont aussi dans `models/` du jeu. Un fichier déjà là et différent est refusé, jamais écrasé : pour refaire un navire retouché, lui donner un autre nom ou effacer l'ancien. Une ligne `Flotte05Patrouille 0 0 0` dans un `.place` le pose, l'eau à Y = 0.

## Ce que chaque navire a

Une `Model` dont la pièce principale est `Coque`, l'avant vers −Z, le pivot au milieu de la ligne d'eau. `Place` pour le capitaine, `Tourelle1`… avec `Arc` et `Cap`, `Bouche1`…, `Sillage1` et `Sillage2`, `Fumee1`…, `Flamme1`…, des boîtes de collision invisibles, et l'attribut `Camp` (1, 2, 3) sur ce qui se repeint. Au plus 7 000 triangles et 18 pièces.

Comme tout modèle « entier », il est invisible dans le vrai Roblox tant que `studio envoi` n'a pas donné ses numéros.

## Les épreuves

`cd studio && blood test navires` : soixante navires de tous les genres dans un jeu, sous le contrat (`contrat_tests.blood`), à flot, dont chaque canon tire sans toucher son propre navire ; les mêmes octets deux fois ; 432 navires (neuf genres, quatre thèmes, douze graines) et quarante flottes de 3 à 12 rangs, chacun lu et dessiné par sculta, de près et de loin ; trois dessins ; et la flotte faite à la main de [`assets/originaux/navires`](../../assets/originaux/navires/README.md).
