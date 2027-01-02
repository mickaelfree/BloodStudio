# Relecture de la vague 5b : le vrai sol lisse, dans un jeu

1er janvier 2027. Base : `task/terrain-branche` (e9fc482b) fusionnée dans `task/relecture-vague-4b`. Chaque faute a été refaite deux fois avec les programmes de `build/`, dans des jeux neufs jetés ensuite. Chaque correction a une épreuve, vue en échec sur l'ancien code.

| | Fautes | Corrigées |
| --- | --- | --- |
| Grave | 2 : S1, S2 | 2 |
| Important | 3 : S3, S4, S5 | 3 |
| Mineur | 4 : S6 à S9 | 2 (S6, S7) |

`plat` ci-dessous veut dire cette fiche, `terrain/Plat.terrain` :

```
terrain Plat
cubes rien
boite Grass 0 -10 0 256 20 256
depart 0 0
```

Les lignes de script vont dans un script du serveur, 1,5 s après l'arrivée du joueur.

## Grave

### S1. On arrive dans la roche, sur du vide ou sous l'eau, et rien ne le dit. Corrigée.

La hauteur du départ était prise avant les gestes. Fiche : `forme plaine`, `taille 256`, `mer non`, `rivieres 0`, `depart 0 0`.

| Commande | Avant | Après |
| --- | --- | --- |
| `bloodstudio-terrain peindre JEU 'remplir Rock 0 20 0 40'` | joueur à y 18,2, dans la roche dont le haut est à 61,8 | joueur à y 65,8, sur la roche |
| `bloodstudio-terrain peindre JEU 'boite Air 0 0 0 60 400 60'` | départ au-dessus d'un trou sans fond, `check` ne dit rien | `check` refuse : « l'arrivée, en 0 0, n'a plus de sol » |
| `eau 0 0 256 256 60` dans la fiche | départ sous 46 studs d'eau, `check` ne dit rien | `check` prévient, et dit quoi écrire |

Code : `Soil.arrive` dans `studio/terrain/jeu/jeu.blood`, `studio/forge/ground.blood`, `studio/forge/compose.blood`. Épreuve : « one arrives on the ground that is there after every stroke ».

### S2. Dans une partie, `MoveTo` porte le joueur au-dessus du vide. Corrigée.

`plat`, puis `root.CFrame = CFrame.new(120, 5, 0)` et `human.MoveTo(Vector3.new(200, 3, 0))`. Le sol finit à x 128.

- Avant : x 136, 144, 152… jusqu'à 200, toujours à y 5, état `Running` ; il ne tombe qu'à la fin de l'ordre. Pareil en nageant au bord d'une île de 256 studs.
- Attendu : il tombe dès le bord. Un essai pouvait donc « prouver » le passage d'un gouffre sans fond.
- Après : y -18,7 à x 136, mort sous -500.

Reste : pendant la chute, `GetState()` dit encore `Running` et non `Freefall`, tant que l'ordre dure.

Code : `pace_` dans `studio/sim/existing_physics.blood`. Épreuve : « one who walks off the edge of the ground falls, and dies under it ».

## Important

### S3. Un bassin creusé par un script fige celui qui s'en approche. Corrigée.

`plat`, puis `T.FillBlock(CFrame.new(60, -6, 0), Vector3.new(60, 12, 60), Enum.Material.Water)` et `human.MoveTo(Vector3.new(60, 3, 0))`.

- Avant : arrêté pour toujours à x 26,9 y 2,3. Le même trou rempli d'air laisse tomber.
- Cause : sur un bord droit la normale est horizontale, et la vitesse de glissade était multipliée par sa part verticale, donc par zéro.
- Après : x 60, `Swimming`.

Code : `pace_`. Épreuve : « one walks off a straight bank into the water, and off a cliff ».

### S4. Deux fiches qui se touchent font un mur, sans un mot. Dite maintenant.

`A.terrain` : `forme ile`, `taille 512`. `B.terrain` : `forme montagnes`, `taille 512`, `decalage 512 0 0`. À z 0, le sol passe de -16,5 à 78,8 entre x 252 et x 260. Ni `check` ni `terrain jeu` n'en parlaient.

Le sol ne change pas : ce n'est pas à l'outil de choisir. `studio terrain jeu` donne maintenant une note : « au bord de A.terrain, le sol saute de 208.4 studs en 256 164, et de plus de 8 sur 100 % de ce bord ». Sous l'eau des deux côtés, rien n'est dit. `check` ne montre pas cette note.

Piste pour la suite : un mot `raccord` qui fond les deux bords.

### S5. Le départ écrit dans une fiche perd contre celui qu'une autre n'a pas écrit. Corrigée.

`A.terrain` : une forme, sans `depart`. `B.terrain` : `depart 20 30`, `decalage 512 0 0`. On arrivait sur A, parce que son nom vient avant. Une ligne écrite gagne maintenant. Si deux fiches l'écrivent, la première gagne encore, et une note dit laquelle ne sert pas.

Épreuve pour S4 et S5 : « two sheets that touch say the step between them and who chose the start ».

## Mineur

### S6. Les notes d'une fiche ne sont dites qu'une fois. Corrigée.

`forme plaine`, `mer non`, `grottes 9`, puis deux fois `bloodstudio-terrain jeu JEU` : la première réponse a des notes, la seconde `"notes":[]`. Le README promet que `build/garde/terrain` ne change que le temps. Les notes sont maintenant gardées avec le sol ; ce qui était gardé avant est refait une fois.

Épreuve : « the notes of a sheet are kept with its ground ».

### S7. `poser` demande deux passages sur une falaise. Corrigée.

`forme montagnes`, `taille 512`, `graine 2`, et dans une carte `add Objet16 -178.0 27.2 -215.8 9.5 11.7 15.1`. Premier `bloodstudio-terrain poser JEU --write` : y 108,74, encore 3,2 studs en l'air. Second : 105,57. Un objet sur 228 dans six formes.

Épreuve : la fin de « what is under the ground or floats is told, and put on it ».

### S8. Un remblai n'élève pas celui qui se tient sur le bloc d'arrivée. Pas corrigée.

`plat`, sans bouger du départ : `T.FillBlock(CFrame.new(0, 10, 0), Vector3.new(20, 12, 20), Enum.Material.Rock)`. Le joueur reste à y 6, dans la roche, et en sort en marchant. À 40 studs de là, sur l'herbe, il monte de 4 à 21. Je n'ai pas de mesure de ce que Roblox fait dans ce cas : à vérifier avant de changer.

### S9. On ne sort pas à la nage d'un bassin fait par un script. Pas corrigée.

Le bassin de S3, puis `human.MoveTo(Vector3.new(110, 3, 0))` depuis le milieu : arrêté à x 91,7, même après `human.Jump = true`. La berge est 2 studs au-dessus de l'eau. Le même bassin écrit dans une fiche (`boite Air 60 -6 0 60 12 60`, `eau 60 0 60 60 0`) se quitte sans peine. Je ne sais pas ce que Roblox fait à cette berge : à vérifier avant de changer.

## Trouvé en lançant toutes les épreuves

- **Une faute à moi, corrigée.** Le commit 01e2231a apprenait `Porte_` à l'écran du kit `zones`, mais pas à son serveur (`kits/zones/code/server/Zones.blood`). Un véhicule restait bloqué devant une barrière ouverte. Vu par `studio proof kits`, essai `barriere`. L'épreuve « the two names of a gate » lit maintenant ces kits aussi.
- **`kits/new try geants` et `kits/old try geants` échouent, pas corrigés.** Partie `Donjon` : « Room 1/4: 2 left » au lieu de la porte ouverte. Cela arrive avec la fusion de `task/grand-essai` (5b2b5e98).
- **`kits/new try tir` et `kits/old try tir` échouent, pas corrigés.** Partie `Body` : il manque « jump: high true ». Cela arrive avec le simulateur de `task/corps-qui-tombe`, avec les kits de la base comme avec ceux de cette branche.
- Avec ses propres kits et son propre simulateur, `claude/elegant-hopper-lkqaj4` (72b63e49) passe les trois essais. Les deux échecs seront donc à revoir à la fusion.
- `studio proof places` n'a pas pu tourner : `bloodstudio-https` n'est pas construit ici. Dix épreuves non faites, donc non réussies.

## Ce qui a tenu

- Pentes, pour un maximum de 45° : 30° et 40° se montent, 50°, 60° et 70° arrêtent et font glisser. Un mur de 40 studs arrête.
- Creuser sous les pieds, remplir sous les pieds, puits sans fond : il tombe, monte, meurt.
- Sortir de la mer : 12 départs sur trois formes (ile, archipel, volcan), 12 sorties. Sur trois formes sans mer, 12 traversées jusqu'au centre sur 12.
- Place reçue : sans fiche, mêmes octets que l'originale ; `peindre` change 4 blocs et ne touche pas `base/Place.rbxl` ; sans la fiche, de nouveau les mêmes octets.
- Annuler après `studio terrain peindre` : la place revient à la même empreinte, et `redo` aussi. Trois gestes, trois retours, un quatrième refusé. Appelé directement, `bloodstudio-terrain peindre` n'écrit pas au journal : passer par `studio`.
- Même empreinte cinq fois de suite, dont quatre en même temps, à 2 048 studs.
- `poser` : 228 objets sur six formes ; seul S7 avait besoin d'un second passage.

Temps et mémoire d'une île, sur quatre cœurs. Mon relevé ne descend pas sous 13 Mo.

| Studs | fabriquer | gardée | `check` | `play` de 20 s | `peindre` |
| --- | --- | --- | --- | --- | --- |
| 1 024 | 0,28 s | 0,05 s | 0,07 s, 18 Mo | 0,12 s, 31 Mo | moins de 0,01 s |
| 2 048 | 1,1 s | 0,18 s | 0,12 s, 27 Mo | 0,22 s, 49 Mo | 0,01 s |
| 4 096 | 2,6 s, 30 Mo | 0,7 s, 21 Mo | 0,31 s, 66 Mo | 0,60 s, 139 Mo | 0,02 s |

`robot` : 0,4 s à 1 024 studs, 0,6 s à 2 048. Quatre fiches de 1 024 studs : 1,3 s, puis 0,3 s. Le README tient.

## Pas relu

- Roblox lui-même : tout est comparé au simulateur et à la documentation.
- 8 192 et 16 384 studs dans un jeu.
- La fenêtre du studio, les outils MCP et l'image du sol.
- G1 de la vague 4b (tailles impaires) est encore sur cette branche ; c'est corrigé dans la base du chef (4c795d7b).
