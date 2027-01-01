# Le monde : une vraie carte depuis un texte

```sh
build/studio world                          # l'aide, et un exemple
build/studio world FICHE.world              # essaie et mesure, n'écrit rien
build/studio world FICHE.world games/JEU    # écrit la carte dans le jeu
build/studio world games/JEU                # la refait depuis games/JEU/monde.world
```

`--terrain SORTIE.rbxl` : la même carte en terrain lisse de Roblox. `--vue SORTIE.rbxl` : la même en blocs, avec sa lumière, pour en faire une image. `--heure 17.7` : l'heure de ces deux fichiers.

```
monde Ile
graine 7
taille 256
forme ile
relief 30
biomes prairie foret
depart sud
lieu Phare nord-est haut modele Phare
lieu Marche ouest modele Etal
chemin Depart Marche
chemin Marche Phare
```

Chaque mot est expliqué par `studio world` seul. Toutes les erreurs sont dites d'un coup, avec leur ligne et une ligne juste. Exemples : `exemples/`.

## Ce qui est écrit dans le jeu

| Fichier | Contenu |
| --- | --- |
| `maps/NOM.scene` | le sol, la mer, les ponts, `Depart`, et une plaque `Lieu_NOM` au milieu de chaque lieu |
| `maps/NOMDecor.place` | les décors : un modèle par ligne |
| `models/*.scene` | nos modèles utilisés ; un modèle du jeu qui a le même nom passe avant |
| `code/server/Monde.blood` | la mer laisse passer le corps, et chaque sol a sa matière |
| `monde.world`, `monde.made` | la fiche, et l'empreinte de ce qui a été écrit |

Un fichier changé ou supprimé à la main n'est jamais réécrit : il est nommé dans `gardes`. Une carte qui échoue à sa preuve n'est pas écrite. Même fiche, mêmes octets.

## Pour un autre outil

- Les commentaires en tête de `maps/NOM.scene` : `# lieu NOM X Y Z rayon R biome B`, `# chemin A B STUDS`, `# vue X Y Z lieux N` (un point de vue, et combien de lieux on en voit).
- La réponse JSON donne aussi `lieux`, `trajets`, `vues`, `blocs`, les densités et `ok`.
- Les blocs portent le nom de leur sol : `Herbe`, `Terre`, `Sable`, `Fond`, `Roche`, `Chemin`, `Place`, `Toit`, `Pont`, `Poteau`, `Eau`. Un thème peut les repeindre par leur nom, sans toucher aux formes.
- `teinte foret 6FC052 84D062 7A5236` : sol, taches et terre d'un biome ; `teinte chemin CFA36C`, aussi `plage` et `mer`. Ce sont `ground patch deep` et `path` d'un `Spot` de `studio/theme`. Le terrain lisse garde ses propres couleurs.
- `decor MODELE BIOME DENSITE` pose n'importe quel modèle de `models/` avec les mêmes règles ; sa taille est lue dans son `.scene`. Un `.sculta` est posé aussi, mais sa taille est supposée (3 studs de pied) et il n'entre pas dans la preuve.
- Le rond d'un lieu (son rayon) est plat et sans décor : il est à celui qui le remplit.

## La preuve

Elle se fait sur les blocs écrits, pas sur la grille qui les a faits :

- **Trajets** : du départ à chaque lieu, à pied, sans sauter (un stud au plus par pas).
- **Sol accessible** : avec les limites de `studio robot` (saut de 6,4 studs), toute la terre est atteinte. On peut aussi repartir de partout.
- **Rien ne flotte** : chaque bloc touche quelque chose qui descend jusqu'à la base.
- **Poids** : nombre de blocs, le plus grand nombre dans un carré de 64 studs, décors pour 1 000 studs carrés.

`game_tests.blood` fabrique ensuite un vrai jeu avec les programmes de `build/`, le joue, et envoie le robot à chaque lieu.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `read.blood` | la fiche, ses erreurs, l'aide |
| `relief.blood` | hauteurs, côte, rivière, biomes |
| `roads.blood` | lieux, chemins, ponts, grottes, pentes |
| `blocks.blood` | de la grille aux blocs |
| `decor.blood` | modèles, points de vue, place des décors |
| `check.blood` | la preuve |
| `walk.blood` | où un corps peut aller : les règles de `studio/robot/ground.blood`, comparées point par point par une épreuve |
| `terrain.blood` | `SmoothGrid` et les deux fichiers `.rbxl` |
| `make.blood` `script.blood` `main.blood` | les fichiers du jeu et la commande |
