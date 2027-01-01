# rig : de Blender à Roblox, et retour

Un fichier d'un autre logiciel devient un mouvement ou un corps pour Roblox. Un mouvement, une carte ou un modèle du studio part dans Blender et revient avec ce qui a changé. Sans Blender, sans réseau. La lecture des formats est dans [fbx](../fbx/README.md).

```sh
build/studio rig lire perso.fbx                    # ce qu'il contient, ce qui est deviné, ce que Roblox refuserait
build/studio rig geste course.fbx games/NOM        # anims/course.anim, et un KeyframeSequence pour R15 et un pour R6
build/studio rig geste pack.glb games/NOM --tous   # tous ses mouvements
build/studio rig corps dragon.glb DOSSIER          # MeshPart, Bone, quatre poids par point, ses mouvements
build/studio rig change vieux.dae neuf.glb         # FBX, DAE, OBJ, STL, PLY, glTF vers GLB
```

Aller et retour :

```sh
build/studio rig sortir games/NOM/anims/saluer.anim saluer.glb     # aussi .scene, .rbxl, .rbxlx, .rbxm, .rbxmx
build/studio rig revenir saluer.glb games/NOM/anims/saluer.anim    # dit ce qui a changé
build/studio rig revenir saluer.glb games/NOM/anims/saluer.anim --write
build/studio rig suivre saluer.glb revenir games/NOM/anims/saluer.anim    # écrit à chaque enregistrement
```

`suivre` refait la commande quand le fichier change. La fenêtre du studio surveille déjà les fichiers du jeu ouvert.

Dans Blender, garder les noms et leur fin (`Mur~12`) : c'est elle qui retrouve l'objet. Une copie (`Mur~12.001`) devient un objet nouveau. Exporter en GLB, avec les réglages de départ.

## Ce qui est deviné, et toujours dit

| Quoi | Comment | Pour le dire soi-même |
| --- | --- | --- |
| Axes, unités | le fichier le dit ; un GLB dont la peau a été posée Z en haut est redressé | |
| Échelle | un corps devient haut de 5,2 studs ; une chose garde un stud par mètre | `--echelle` |
| Quel os est quoi | son nom (Mixamo, Unreal, 3ds Max, Rigify, VRM, Roblox), sinon sa place, quel que soit le côté où le corps regarde | `--os FICHIER`, une ligne par os : `cuisse_d MonOs` |
| Pose debout | celle où la peau a été posée, sinon celle du fichier ; s'il n'y en a pas, les axes des os viennent du mouvement | `--repos FICHIER` |
| Sol, boucle, tapis roulant | la hauteur des pieds, la première et la dernière pose, la vitesse des pieds posés | |

Un pied posé est tenu à sa place, puis la jambe est pliée pour l'atteindre.

## Ce que Roblox accepte

`lire` et `corps` le vérifient. Les nombres viennent de [Roblox/creator-docs](https://github.com/Roblox/creator-docs), révision 5ed90bf4.

| Limite | Ce que fait l'outil |
| --- | --- |
| 20 000 triangles par forme | coupe en morceaux sur les mêmes os, et propose d'alléger |
| quatre os par point | garde les quatre plus forts, et dit le poids perdu |
| 2 048 studs de côté | refuse, et donne l'échelle qui passe |
| une image par forme | une forme par image |
| boutique d'avatars : tête 4 000, torse 1 750, bras et jambes 1 248, corps 10 742, accessoire 4 000 | le dit, avec de combien alléger ; un jeu n'a pas ces limites |
| cages `_OuterCage`, `_InnerCage` | dit celle qui manque, n'habille rien ou n'a pas d'UV |

## Ce que chaque original sait faire

| Chez eux | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| **ozz-animation** : lire un squelette et le poser à un instant | oui | fait, dans `fbx` | mêmes os que `gltf2ozz` sans son allègement, cinq instants : Cesium Man (19 os) à 0,0001 m ; course, marche et trot (75 os) à 0,0033 m. ozz range ses places sur 16 bits |
| ozz : fondu, couches, IK en jeu | Roblox le fait avec `Animator` et `IKControl` | laissé | |
| ozz : alléger les courbes | oui | un `KeyframeSequence` et un `.anim` gardent les poses utiles ; l'écart est écrit | test |
| **Blender, Rokoko, Auto-Rig Pro** : porter un mouvement sur un autre corps | oui | fait pour R15 et R6 | 45 mouvements d'une bibliothèque libre et 3 d'ozz : un pied posé glisse de moins de 0,003 stud |
| Visage : 52 formes d'ARKit, visèmes | oui | fait : `NumberPose` sous `FaceControls`, 50 commandes de Roblox | test ; jamais joué dans Roblox |
| Doigts, queue, cape | pas d'os pour eux en R15 | laissés par `geste`, gardés par `corps` | |
| **Greffon Blender de Roblox** : envoyer au compte | le studio n'envoie jamais | laissé ; un fichier à la place | |
| Greffon : garder le lien entre l'objet et sa source | oui | fait par le nom | aller et retour par Blender 5.3.1 : rien de changé, rien d'écrit |
| Rig d'un corps à soi | oui | fait : `.mesh` 4.01 avec os, `.rbxm` | les points pliés par nos os et par le fichier à moins de 0,01 stud ; jamais ouvert dans Roblox |
| Couper un corps en 15 formes R15, faire ses cages | oui, pour la boutique | **manque** : c'est un travail de modeleur, l'outil dit seulement ce qu'il faut | |
| Commandes de visage dans une tête à soi (`FACS`) | oui | **manque** : pas fait ; `geste` donne le mouvement du visage, pas les commandes d'une tête neuve | |

## Ce qu'il faut savoir

- Le contrôle du studio refuse une partie de 24 des 45 mouvements : roulade, chute, épée, nage, saut sans sa ligne `saut`. Le `.anim` est écrit quand même, avec chaque refus ; le `KeyframeSequence` vient du mouvement entier, pas du texte.
- Un `.anim` écrit ne redevient pas identique quand le mouvement vient d'ailleurs : ses poses approchent le fichier, et l'écart est dit en studs. Un mouvement du studio sorti puis revenu, lui, garde son texte lettre pour lettre ; seules les lignes des parties touchées changent.
- Un os de Roblox n'a pas de taille : un os étiré garde sa place seule.
- Rien n'est envoyé à Roblox : `corps` garde les `.mesh` et l'image de couleur de chaque pièce dans le dossier `Formes` du modèle, comme `studio model`, et les écrit aussi à côté ; leurs numéros restent à remplir. Les images de relief, de rugosité, de métal et de lumière sont écrites à côté, pas dans le modèle.

## Un seul lecteur de GLB

C'est `fbx`, pas celui de Sculta : il lit en plus Draco, meshopt, les données creuses, les squelettes, les mouvements et six autres formats, et n'a aucun droit sur la machine. `correctifs/sculta-un-seul-lecteur.patch` fait passer Sculta par lui : `git apply studio/rig/correctifs/sculta-un-seul-lecteur.patch` depuis la racine ; il ajoute un `workspace.blood` et un `package.lock` à la racine. Ses 77 tests passent, et cinq GLB donnent le même modèle avant et après. `studio/model/gltf.blood` reste : il relit nos propres fichiers sans partager une ligne avec ce qui les écrit.

`correctifs/brancher-rig.patch` ajoute la commande aux fichiers partagés du studio (`git apply` aussi). Les deux correctifs s'effacent une fois appliqués.

## Sources

[ozz-animation](https://github.com/guillaumeblanc/ozz-animation), Guillaume Blanc, MIT, et le [greffon Blender de Roblox](https://github.com/Roblox/roblox-blender-plugin), MIT : lus et comparés, rien n'en est copié. Les noms des os viennent des fichiers de chaque logiciel.
