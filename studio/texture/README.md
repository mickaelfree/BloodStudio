# Des matières qui se répètent sans couture

```
studio texture FICHE.texture [DOSSIER]       les quatre images et une planche, dans build/textures par défaut
studio texture pierre [DOSSIER]              pareil avec une matière du dépôt (matieres/)
studio texture --atlas NOM DOSSIER FICHE…    de 1 à 16 matières dans les mêmes images, et NOM.json pour leurs places
studio texture --list                        matières, calques, et chaque réglage avec ses limites
```

`--sans-planche` écrit seulement les images. `--taille N` change le nombre de pixels d'un côté : 64, 128, 256, 512 ou 1024.

La planche montre la matière sur une boule, un cube et un sol, de jour puis de nuit, et chaque image répétée deux fois dans les deux sens. Elle est dessinée par `studio/render`, à partir d'une vraie place Roblox avec une `MaterialVariant`. Le processeur la dessine. `BLOODSTUDIO_ENGINE=gpu` demande la carte graphique ; si elle manque, la planche n'a que les images, et la réponse contient `sans_vue`.

Matières : `pierre`, `planches`, `briques`, `herbe`, `neige`, `metal`, `tissu`, et une par style de jeu : `arene-dalles`, `bonbon-sucre`, `grimoire-cuir`, `pirate-pont`.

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
- Calques : `bruit`, `briques`, `planches`, `pierre`, `herbe`, `neige`, `metal`, `tissu`, `bonbon`, `pepites`, `pois`, `usure` (bords qui dépassent), `salete` (creux).
- Partout : `couleurs`, `relief`, `rugosite MIN MAX`, `brillant` (métal), `opacite`, `comble` (efface le relief du dessous), `graine`, `melange normal|multiplie|ajoute`, `masque`.
- Masques, quatre au plus par calque, multipliés entre eux, `inverse` à la fin pour retourner : `bruit VAGUES SEUIL DOUX`, `aretes SEUIL DOUX`, `creux SEUIL DOUX`, `haut SEUIL DOUX`, `bas SEUIL DOUX`, `cases PART` (une part des briques, pierres ou lames).
- `roblox NOM` impose la matière de base proposée.

Une erreur donne sa ligne et ce qui est possible. Un décalage ou un nombre de fils qui ferait une faute au bord est refusé.

## Sans couture : la mesure

`couture` donne, pour chaque image, l'écart moyen (sur 255) entre la dernière et la première colonne, puis entre la dernière et la première ligne (`bord`), le pire entre deux voisines à l'intérieur (`pire_dedans`) et la `moyenne`. Si le bord dépasse le pire de plus d'un dixième, `sans_couture` est faux et le statut est 1.

Cette mesure ne voit pas une petite couture dans une image pleine de joints nets. L'essai vérifie donc aussi que chaque calque redonne la même valeur un tour plus loin.

## Dans Roblox

Rien n'est envoyé. Une fois les images envoyées par leur auteur : `ColorMap`, `NormalMap`, `RoughnessMap`, `MetalnessMap` d'une `MaterialVariant`, avec `StudsPerTile` égal à `studs`.

Sans envoi, `sans_envoi` propose la matière de base la plus proche et la `Color` à donner à la pièce. Le choix vient du calque principal ; `ecart` est ce qui reste entre les deux couleurs moyennes, sur 255. Le dessin des matières de Roblox n'est pas dans ce dépôt : il n'a pas été comparé.

`perdu` dit ce que Roblox ne garde pas. Un atlas sert aux UV d'un `MeshPart` : une `MaterialVariant` répéterait l'atlas entier.

## Limites

- Aucune image n'a été essayée dans Roblox Studio.
- Une boule montre une coupure entre ses faces : elle vient de la façon de poser une matière sur une boule, pas des images.
- Même fiche, même programme : mêmes octets. La planche aussi, sauf celle d'une carte graphique.
