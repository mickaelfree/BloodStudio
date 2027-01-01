# Un effet de grand moteur, reporté dans Roblox, avec ce qu'il perd

```
bloodstudio-effets comparer FICHE.effet DOSSIER     atelier à gauche, Roblox à droite, et les nombres
bloodstudio-effets etapes FICHE.effet DOSSIER       l'effet construit couche par couche
bloodstudio-effets ajouter FICHE.effet JEU          les modules dans le jeu, les images dans JEU/build/effets
bloodstudio-effets jouer FICHE.effet DOSSIER        les vrais scripts, joués sans Roblox, à côté du report mesuré
bloodstudio-effets importer IMAGES NOM JEU          une suite de PNG d'un autre logiciel
```

`--style net|dessin`, `--cible telephone|ordinateur` (téléphone par défaut), `--garde planche` pour imposer un moyen là où il existe. Fabriquer le programme : `bash tools/build-tools.sh effets`.

Dix effets dans `fiches/` : `gerbe-de-glace`, `jet-de-feu`, `foudre`, `choc-au-sol`, `portail`, `soin`, `poison`, `niveau`, `tornade`, `champignon-de-feu`.

## La fiche

```
effet foudre
duree 1.5                 # secondes
taille 20                 # studs vus par la caméra
vise 0.42                 # hauteur regardée, en part de la taille
graine 6
couleurs #2a2fd0 #4f8dff #b6dcff #ffffff     # du bord au cœur

couche poussiere
  forme fumee
  nombre 34
  nait 0.4 0.5            # de la seconde 0,4 à 0,5
  vit 0.6 1
  grandeur 1 2.2          # studs, du milieu au bord pour une image
  courbe 0:0.5 1:1.4      # la grandeur au cours de la vie
  opacite 0:0.8 1:0
  depart cercle 1.5       # point, cercle, disque, boule
  vers dehors 8           # haut, bas, dehors, dedans, partout ; degrés au-dessus du sol
  vitesse 8 15
  frein 2.6
```

- Images : `flamme`, `fumee`, `braise`, `anneau`, `etincelle`, `lueur`, `rune`, `croix`, `bulle`, `etoile`, `chevron`, `carre`, `fissure`.
- Morceaux 3D : `cristal`, `roche`, `eclat`, `cube`. Bandes : `ruban`, `eclair`, `colonne`. Et `lumiere`.
- Autres mots : `hauteur`, `angle`, `poids`, `remous`, `tourbillon` (degrés par seconde autour du milieu), `pose face|vitesse|sol`, `tourne`, `eclat`, `jour` (part de la lumière reçue), `avance`, `traine`, `haute`, `portee`, `rebondit`.

## L'atelier et le report

L'atelier calcule chaque chose seule, à 60 pas par seconde, et la dessine avec `studio/render`. Il ne compte ni particules, ni pièces, ni lampes. Le report est dessiné par le même moteur, avec les lignes qu'un jeu envoie (`docs/PLAY.md`).

Chaque couche reçoit plusieurs réponses. Toutes sont dessinées, la moins perdante est gardée :

| Couche | Réponses essayées |
| --- | --- |
| images | particules en 4 x 4, en 8 x 8, ou une `planche` |
| morceaux | pièces de Roblox (deux angles pour une pointe, deux blocs pour une pierre) ; les petits aussi en particules |
| ruban | `Trail`, ou `planche` |
| éclair, colonne | `Beam`, ou `planche` |
| lumière | `PointLight` |

La `planche` est la couche entière de l'atelier, dessinée d'avance de face en 64 images et jouée par une seule particule. Elle montre le même côté à tout le monde : la seconde caméra la punit. Jamais pour ce qui file (`pose vitesse`) : une étincelle y paraît double, et la mesure ne le voit pas.

## Les limites de Roblox

Lues le 1er janvier 2027 dans [github.com/Roblox/creator-docs](https://github.com/Roblox/creator-docs/tree/main/content/en-us) :

| Limite | Où |
| --- | --- |
| 400 particules par seconde pour un émetteur, 100 sur téléphone ; 20 secondes de vie ; 30 images par seconde ; 2 x 2, 4 x 4, 8 x 8 ou au choix | `effects/particle-emitters.md` |
| 20 points dans une courbe | `reference/engine/datatypes/NumberSequence.yaml` |
| la page est un multiple exact de sa grille | `reference/engine/classes/ParticleEmitter.yaml` |
| image de 1024 conseillée, 4096 au plus | `art/modeling/texture-specifications.md` |

La documentation ne donne pas de nombre de particules à la fois. 260 particules, 110 pièces (plus 24 par couche de petits éclats) et 10 traînées sur téléphone (700, 260 et 24 sur ordinateur) sont un choix d'ici.

## La perte

Mêmes huit moments, deux caméras, chaque couche seule dans la scène. De 0 (pareil) à 100 (plus rien) :

- `surface` : place couverte, comparée sur 240 cases de l'image ;
- `couleur` : écart moyen, 60 niveaux sur 255 valent 100 ;
- `contour` : longueur du bord ;
- `moment` : avance ou retard, un dixième de la durée vaut 100 ;
- `perte` : 35 % de la première, 25 % des deux suivantes, 15 % de la dernière.

`hasard` est la perte entre l'atelier et lui-même avec une autre graine : en dessous, rien à gagner. `sert` est faux quand l'image change de moins de 2 % sans la couche, à son meilleur moment. Les lampes sont mesurées à part, car elles éclairent tout le sol.

`cout` : particules à la fois, émetteurs, pièces, bandes, lampes, combien de fois les carrés remplissent l'écran, et mémoire des images sans compression. Ce sont des comptes, pas des millisecondes : aucun téléphone n'a été mesuré.

Mesuré, cible téléphone :

| Effet | Perte `net` | Perte `dessin` | Particules | Pièces | Écrans remplis | Images | Ne sert à rien (`net`) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| gerbe-de-glace | 14,4 | 13,7 | 101 | 132 | 3,1 | 8,0 Mo | — |
| jet-de-feu | 9,6 | 9,1 | 100 | 32 | 1,7 | 20,0 Mo | — |
| foudre | 15,9 | 15,1 | 93 | 44 | 2,6 | 19,2 Mo | — |
| choc-au-sol | 13,6 | 13,1 | 123 | 108 | 4,0 | 18,7 Mo | `onde` |
| portail | 6,4 | 5,2 | 38 | 20 | 0,6 | 9,7 Mo | — |
| soin | 6,6 | 4,3 | 41 | 0 | 0,9 | 15,3 Mo | — |
| poison | 13,6 | 15,4 | 73 | 0 | 2,6 | 17,7 Mo | — |
| niveau | 10,1 | 7,9 | 98 | 0 | 2,6 | 16,7 Mo | — |
| tornade | 22,0 | 21,2 | 47 | 48 | 1,2 | 28,0 Mo | `sol` |
| champignon-de-feu | 12,7 | 13,9 | 204 | 92 | 7,1 | 30,7 Mo | `pied` |

Les étincelles, les éclats et les éclairs perdent le plus (de 20 à 45 seuls) : ce sont des traits fins placés au hasard, et `hasard` y dépasse déjà 25.

![Gerbe de glace](planches/gerbe-de-glace.png)

Étape par étape : [`planches/tornade-etapes.png`](planches/tornade-etapes.png), [`planches/champignon-etapes.png`](planches/champignon-etapes.png).

## Dans un jeu

```
let Joueur = require(ReplicatedStorage.EffetsJoueur)
let stop = Joueur.play(require(ReplicatedStorage.EffetFoudre), CFrame.new(0, 0, 0))
```

Côté client. L'effet se range tout seul deux secondes après sa fin. Rien n'est envoyé à Roblox : une fois les images envoyées par leur auteur, écrire leurs numéros dans `Images` du module. Refaire l'effet les garde.

## Depuis Unreal, Blender ou un autre logiciel

- Une suite de PNG de même taille, sur fond transparent ou noir : `importer DOSSIER boule JEU --par-seconde 30 --haute 12`.
- Une planche déjà coupée en cases, comme celle du [Baker de Niagara](https://dev.epicgames.com/documentation/en-us/unreal-engine/niagara-flipbook-baker-quick-start-guide-in-unreal-engine) : `importer planche.png boule JEU --decoupe 8x8`.
- Toutes les images sont recadrées pareil. La réponse donne la grille, la case, et la perte des images elles-mêmes (taille et moments).
- Un `.uasset` n'est pas lu : c'est un format fermé. Aucune description publique d'un export en texte de Niagara n'a été trouvée.

## Limites

- Jamais essayé dans Roblox. Le témoin des deux côtés est le moteur du studio.
- Un tourbillon de particules tourne en bloc avec leur pièce ; les particules `vitesse` ne regardent pas ce mouvement, et `remous` est perdu.
- Les effets sont faits pour un sol plat.
