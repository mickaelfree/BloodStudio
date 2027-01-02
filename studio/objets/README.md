# Le paquet `objets`

Ce qui remplit une carte, un par un ou par centaines : arbres, rochers, lampes, étals, véhicules, statues, maisons et tours où l'on entre, et des pièces qui se raccordent sur une grille. Tout est fait par des règles : la même fiche redonne les mêmes octets.

```sh
bash tools/build-tools.sh objets
build/bloodstudio-objets                         # l'aide et un exemple
build/bloodstudio-objets mots                    # thèmes, familles et dessins
build/bloodstudio-objets FICHE.objets DOSSIER    # un objet, plusieurs, ou des centaines
build/bloodstudio-objets FICHE.objets DOSSIER --maille      # en plus : maillages, GLB, images, objets.rbxm
build/bloodstudio-objets FICHE.objets --jeu games/NOM       # chaque objet entier et lisse dans models/ du jeu, avec ses collisions et sa forme de loin
build/bloodstudio-objets FICHE.objets DOSSIER --sans-vue    # sans la planche
```

```
lot Cote                         themes x familles, jusqu'au nombre
  themes village pirate          ou tous
  familles tout cloture pont     tout : les treize familles d'objets seuls
  nombre 60
  graine 7

objet Auberge du Port            un objet choisi
  theme pirate
  famille maison
  dessin etage
  graine 3
```

Thèmes : `village pirate desert neige ville espace foret mine marche ecole`. Familles seules : `arbre plante rocher caisse lampe banc etal panneau statue puits vehicule maison tour`. Sur une grille : `cloture mur` (8 studs), `rempart route pont` (16 studs).

## Ce qui sort

| Fichier | Pour quoi |
| --- | --- |
| `planche.png` | à regarder d'abord ; `planche-maille.png` avec `--maille` |
| `models/NOM.scene` | l'objet en blocs, pour `models/` d'un jeu, un `.place`, ou `lieu … modele NOM` et `decor NOM prairie 2` d'une carte |
| `loin/NOM.scene` | le même en douze blocs au plus |
| `objets.json` | taille, faces, salles, objet le plus proche et sa ressemblance |
| `mesh/`, `images/`, `glb/` | un maillage par objet et un de loin, une image de matière par thème, un GLB par thème |
| `numeros.txt`, `objets.rbxm` | noter les numéros donnés par Roblox, relancer : modèles, collisions en blocs invisibles et versions lointaines sont prêts |

Rien n'est envoyé sur Roblox.

## Ce qui est contrôlé à chaque objet

- **Silhouette** : face, côté et dessus, à la même échelle, aussi tourné d'un quart. À 90 % de ressemblance, l'objet est refait avec une autre graine, puis un autre dessin. Une route ressemble à une route : les pièces d'une grille ne sont comparées que dans leur thème, et pas à celles de leur jeu de pièces. Un `objet` choisi n'est pas refusé, sa ressemblance est dite.
- **Poids** : 1 500 faces au plus, en blocs et en maillage.
- **Entrer** : un corps de deux studs sur cinq va du dehors à chaque salle, étage et toit de tour, par des marches d'un stud, sans sauter. Porte de quatre studs.
- **Faces** : jamais deux couleurs dans le même plan.

## Raccorder

L'avant d'un objet regarde +Z. Pièces : `Droit` (est-ouest), `Coin` (est et sud), `Te` (est, ouest, sud), `Croix`, `Bout` (est), puis `Porte`, `Escalier`, `Rampe` ou `Passage`. Dans un `.place`, le cinquième mot tourne d'un quart : l'est devient le nord. Le bord d'une pièce est le même dans tout son jeu, à moins d'un sixième de stud ; `Escalier` ouvre les créneaux du nord là où il arrive. On marche à 4 studs sur un pont, à 12 sur un rempart. Exemples : `kits/decors/lieux/Village.place` et `Port.place`.

## Limites

- En blocs, tout est droit : une poutre penchée est un petit escalier. Le maillage est lisse.
- Une maison sur pilotis (`salles` à 3 studs) ne peut pas être le `modele` d'un `lieu` de `studio world`, qui cherche le sol du centre à moins d'un stud et demi. La poser dans un `.place`.
- Un mur, un arbre ou une vitre arrêtent le corps ; le kit `decors` laisse passer les feuilles et allume les lampes.
- Les maillages n'ont été relus que par les outils du studio, pas par Roblox.

## Dans le code

`lire` lit la fiche, `themes` donne couleurs et matières, `formes` les solides et leurs blocs, `nature` `mobilier` `reperes` `batiments` `raccords` les dessins, `marche` entre, `serie` compare et refait, `maillage` `sortie` `vue` écrivent. Un dessin de plus : une branche dans sa famille et son mot dans un thème ; `essais_tests.blood` les essaie tous. `maths`, `lettres`, `image` viennent de `studio/armes`, qu'un autre programme ne peut pas prendre comme dépendance.
