# vfx : les effets d'un jeu, à régler en les voyant

Pour un jeu qui a le kit `attaques` (`studio add JEU attaques`). Ce qui fait une belle attaque est dans `docs/ATTAQUES.md` ; ici, comment la changer.

```sh
build/studio vfx games/Mine effets                            # les effets du jeu
build/studio vfx games/Mine regler orbe                       # tout ce qui se change, avec ce que chaque mot accepte
build/studio vfx games/Mine regler orbe taille=1.4 couleur=#ff8a1e --write
build/studio vfx games/Mine regler pluie forme=glace --write  # un effet de plus ; forme=rien : ses couches seules
build/studio vfx games/Mine prise orbe                        # le joue : ses moments, son coût, la version simple
build/studio vfx games/Mine regler orbe taille=2 --essai --write   # un second essai, hors du jeu
build/studio vfx games/Mine comparer orbe                     # les deux, moment par moment, en une image
build/studio vfx games/Mine garder orbe --write               # le second prend la place ; --non le jette
build/studio vfx games/Mine ecouter orbe --musique            # ses sons à leur heure, et lequel en couvre un autre
build/studio vfx games/Mine orbe --oeil victime               # la planche, par les yeux de qui est touché
build/studio desk games/Mine                                  # Plus, Effets et sons
```

La fenêtre, MCP et la ligne de commande passent par ces commandes, et rien d'autre.

## Une feuille

`regler NOM --texte` la rend. Ce que le kit sait déjà régler (dégâts, zone, durées, couleur, touche) reste dans `AttaquesSettings` ; le reste est dans `effets/NOM.effet`, et disparaît quand il ne sert plus.

```
forme lames            # une des douze formes du kit, ou rien
taille 1.4             # de tout ce que la forme dessine ; de même nombre, secousse, lumiere

couche braises image
  image etincelle
  debut eclat          # un des huit moments, puis un retard en secondes
  retard 0.1
  dure 0.6
  lieu cible           # cible lanceur chemin sol
  couleur 0:clair 1:#ff5078      # vif clair air noir : les couleurs de l'élément
  nombre 24
  taille 0:1 0.3:6 1:0           # part de la vie, puis valeur
```

| Couche | Ce qu'elle fait |
| --- | --- |
| `image` | des grains qui montrent une des vingt images ; `pose` : `face`, `sol`, `elan` |
| `lumiere` | une lampe, sa force en courbe |
| `secousse` | la caméra de ceux qui sont près, en courbe |
| `arret` | l'air se fige et la forme attend, 0,4 s au plus. Les dégâts gardent leur heure |
| `son` | un son du kit `sons` : `hauteur` en demi-tons, `volume`, `depuis` et `dure` pour le couper |

Changer un mot : `MOT=VALEUR`, `COUCHE.MOT=VALEUR`, `ajoute=NOM:GENRE`, `enleve=NOM`. Dans une courbe, `/` vaut une espace. Une valeur impossible est refusée avec ce qu'il faut écrire, et rien ne change.

Un effet qui a des couches devient un module, `AttaqueNOMRegle`, que le kit trouve par son nom ; `AttaquesCouches` est commun à tous. Les deux sont écrits par `regler` : changer la feuille, pas eux. Le joueur qui a choisi `Doux` n'a ni secousse ni arrêt.

## Le coût

Compté dans la prise, le même à chaque fois : grains, rubans, pièces et lumières en même temps, instructions de l'image la plus lourde. Dit trop lourd : plus de 150 grains, 60 rubans, 130 pièces, 2 lumières, ou 400 000 instructions ; entre 200 000 et 400 000, un à-coup. **Ces limites sont des suppositions** (`studio/vm/README.md`), jamais mesurées sur un téléphone. La version simple est celle que le kit dessine quand il y a foule.

## Fichiers

| Fichier | |
| --- | --- |
| `feuille.blood` | les mots, ce que chacun accepte, lire et écrire |
| `couches.blood` | le moteur des couches, et le module d'un effet |
| `prise.blood` | jouer une fois, garder chaque pas, compter |
| `regler.blood` | les commandes, les sons |
| `fiche.blood` | une attaque en huit lignes |
| `film.blood`, `video.blood` | la planche, la vidéo |
| `a-brancher.patch` | les outils MCP, l'aide de `studio`, `CLAUDE.md` et le manuel de la fenêtre : `git apply`, par le chef |

## Limites

- Jamais essayé dans le vrai Roblox : la prise vient de notre moteur.
- `taille` ne change pas le rayon des anneaux de la forme `lame`, que le kit calcule à chaque image.
- Une couche `son` ne s'entend dans le jeu que si le son a son numéro dans `SonsSettings.Files`.
- `prise --ici X Y Z ANGLE` joue dans la carte du jeu, sans ses scripts. Un jeu reçu de Roblox n'a que la scène nue.
- Ce qui couvre un son est calculé bande par bande, pas écouté.
