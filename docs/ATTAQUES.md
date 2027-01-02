# Attaques : effets et sons, en Blood

But : une commande, et un jeu Roblox a une belle attaque qui se voit, s'entend et se règle. Tout est original et fabriqué par du Blood : aucune image, aucun son, aucun nom ni personnage d'un dessin animé ou d'un autre jeu.

```
studio add MonJeu attaques               ajoute les douze attaques
studio vfx MonJeu NOM                    douze moments de l'attaque, sur une planche
studio vfx MonJeu NOM --film NOM.mp4     toute l'attaque en vidéo, avec ses sons
studio vfx MonJeu toutes                 chaque attaque à son meilleur moment, sur une planche
studio vfx MonJeu fiche                  un exemple de fiche à copier
studio vfx MonJeu fiche FICHE --write    une attaque nouvelle, sans code
studio vfx MonJeu regler NOM             ses nombres, ses courbes, ses couches : studio/vfx/README.md
studio vfx MonJeu images                 les vingt images à envoyer sur Roblox
```

Pour regarder : `--jour`, `--doux` (sans éclair ni secousse), `--simple` (ce que voit un téléphone quand il y a foule), `--sans IMAGE` (une couche en moins), `--at MOMENT:PART` (un instant, de 0 à 1), `--size LxH`.

## Les douze attaques

![Une image de chaque attaque, dans l'ordre du tableau](../studio/vfx/planches/toutes.png)

| Nom | Idée | Touche |
| --- | --- | --- |
| `orbe` | deux énergies s'enroulent au-dessus de la tête et deviennent une boule à coque noire | R |
| `vague` | un rayon tenu : cœur blanc mince, gaine vive, corolle ouverte en arrière autour des mains | X |
| `lame` | deux coups d'épée : la courbe d'abord, le feu sur son bord ensuite | ] |
| `explosion` | un point calme, puis boule pâle, champignon de feu, champignon de suie | H |
| `fleche` | un arc de lumière plus grand que le corps, une flèche, des éclats derrière la cible | [ |
| `souffle` | une inspiration, puis un cône de flammes tourné par la bouche | B |
| `foudre` | un fil mince descend, un temps, puis la colonne tombe du ciel | L |
| `glace` | des lames sortent du sol l'une après l'autre, la dernière est immense, tout se brise | P |
| `ombre` | l'ombre du corps s'allonge, des bras sortent de la flaque et referment une coque | 0 |
| `terre` | deux mâchoires de roche se lèvent et se ferment | 7 |
| `vent` | une tornade de peu de rubans avance, un tas de poussière tourne à son pied | 8 |
| `lames` | un éventail de lames s'ouvre dans le dos, se plante autour de la cible, puis la traverse | 9 |

Les sons sont ceux du kit `sons`. Les six dernières attaques empruntent pour l'instant ceux d'une des six premières (`Sound` dans les réglages).

## Une attaque nouvelle, sans code

```
nom        tempete      # un seul mot en minuscules, celui que les scripts diront
element    foudre       # feu glace foudre ombre terre vent eau lumiere poison energie plasma
forme      lames        # une des douze attaques
rythme     vif          # vif normal lourd
puissance  3            # de 1 à 5 : dégâts et attente montent ensemble
touche     Y            # facultatif : sans touche, seul un script la lance
couleur    #ff5078      # facultatif
portee     80           # facultatif : de 8 à 200 studs
style      dessin       # facultatif : net ou dessin
```

Les trois premières lignes suffisent. La fiche devient une ligne de `AttaquesSettings.blood`, faite sur celle de la forme : tout y reste réglable, et une mise à jour du kit ou une nouvelle fabrication du jeu la garde. Écrire de nouveau la même fiche ne change rien ; la changer remplace la ligne. Le `rythme` change l'attente avant le coup, la vitesse du projectile et la suite, jamais l'écart entre les coups.

- `net` : noir, tranchant, peu de tons. C'est le style sans rien dire.
- `dessin` : boules, étoiles, poussière ronde, décor qui reste clair.

## Une attaque est une suite de moments

`charge`, `calme`, `depart`, `trajet`, `contact`, `pression`, `eclat`, `apres`. Chaque moment a une durée dans les réglages. Effets, sons, pose du corps, caméra et dégâts partent de ces mêmes moments : rien n'a son propre chronomètre. L'événement `AttaquesMoment` annonce `(son, moment, position, numéro, secondes, pièce)`, et le son s'y branche.

## Ce qui fait la qualité

Ces règles viennent d'images publiques de bonnes attaques. Les vidéos données en exemple n'ont pas pu être lues : seules leurs images publiques ont été regardées.

**Le temps**

- D'abord une annonce calme : plan proche, nuit bleue, une seule chose qui bouge. Elle a son propre moment ; sans elle, le coup n'a pas de force.
- Puis tout part d'un coup, s'arrête une fraction de seconde au contact, le corps presque en silhouette, et repart.
- Une explosion a trois moments différents, pas trois couches en même temps : boule pâle, feu, suie.
- La retombée compte : pierres, poussière, sol qui garde une seule couleur vive et refroidit.

**Les formes**

- Une ou deux grandes formes, puis peu de petites, de tailles très différentes. Pas de confettis.
- Une gerbe a une colonne très haute et mince, des pointes inégales, deux ou trois traits fins qui vont loin, et de gros rochers autour.
- Le feu est un point qui fonce : des langues longues, accrochées vers l'arrière, trois tons francs, la suie seulement à la queue.
- Un rayon n'est jamais un tube régulier : cœur blanc mince, gaine plus large, filaments, étoile dure au contact.
- Une tornade : peu de rubans blancs, et un tas de terre qui tourne au pied.
- Chaque image d'une flamme a un autre contour : une image animée où chaque point a son heure d'extinction, jamais une image fixe qui glisse ou pâlit.

**Les tons**

- Des aplats nets, deux ou trois tons par matière, des bords coupés, presque pas de flou.
- L'effet est la seule chose très claire : le décor passe au gris bleu. Le contraste vient du noir, pas de plus de blanc. Le blanc reste sous un quart de la forme.
- La force agit sur le lieu : lumière sur le sol et les corps, poussière, pierres, air, corps poussé.

**La preuve**

- Montrer l'attaque couche par couche (`--sans IMAGE`), et retirer toute couche qui ne change rien.
- Comparer avant et après au même instant, avec la même caméra, un seul changement à la fois.

**Le joueur**

- Trois éclairs au plus par seconde, pour tout l'écran et non par attaque. Le réglage `Doux`, ou l'attribut `AttaquesDoux` d'un joueur, enlève éclairs et secousse.
- Le serveur décide qui est touché et le rythme des attaques. Le client dessine. Tout est rendu à la fin, même si l'attaque est coupée ou si le joueur part.

## Ce que dessine un téléphone

Au plus, au même instant, pour une attaque seule. À droite, la même quand plus de `MostFull` attaques se dessinent ensemble. Les pièces comptent aussi les points invisibles qui portent un effet.

| Attaque | Grains | Pièces | Rubans | Lumières | Simple : grains | pièces | rubans |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `orbe` | 121 | 73 | 2 | 1 | 71 | 47 | 2 |
| `vague` | 92 | 69 | 13 | 1 | 45 | 36 | 13 |
| `lame` | 69 | 49 | 26 | 1 | 37 | 29 | 18 |
| `explosion` | 111 | 60 | 0 | 1 | 62 | 36 | 0 |
| `fleche` | 92 | 56 | 14 | 1 | 50 | 29 | 14 |
| `souffle` | 54 | 36 | 11 | 1 | 24 | 16 | 7 |
| `foudre` | 49 | 63 | 58 | 1 | 29 | 36 | 36 |
| `glace` | 77 | 126 | 0 | 1 | 51 | 73 | 0 |
| `ombre` | 76 | 34 | 56 | 1 | 47 | 25 | 32 |
| `terre` | 117 | 43 | 2 | 1 | 81 | 33 | 2 |
| `vent` | 81 | 53 | 40 | 0 | 44 | 36 | 20 |
| `lames` | 102 | 64 | 57 | 1 | 51 | 39 | 45 |

`studio vfx` redonne ces nombres à chaque planche. `tests/studio_attaques.sh` refuse plus de 150 grains.

## Écrire une forme de plus

Un module `AttaqueNOM.blood` a une fonction par moment, `open` au début et `frame` à chaque image. Il reçoit `run` et dessine avec `run.Scene` : ce qui est créé par la scène est rendu par elle. Ces champs de `run` sont déjà pris, ne pas les écrire : `Id Attack Sound Scene Plan Whole Next Now Character From Target Look Carrier Radius Range Poses Held Moment Closed`, et après `Effets.place` : `Floor Stone Rock Material Soil Here Flat Way`. Les dessins sont gris et prennent la couleur de l'élément : une attaque nouvelle n'a pas besoin d'une image nouvelle.

## Images et sons sur Roblox

Un vrai jeu ne lit que des fichiers déjà envoyés sur Roblox. Les numéros sont des réglages vides, jamais inventés ; sans eux, l'attaque marche avec les images fournies par Roblox (`rbxasset://textures/particles/`) et sans son, et l'aperçu de Blood Studio montre les fichiers du disque. Rien n'est envoyé sans l'accord du propriétaire.
