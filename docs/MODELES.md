# Des modèles 3D peints

Un modèle est un texte, `models/NOM.sculta`. Le studio en fait la forme, la peinture, les contrôles et quatre vues. Ni Blender, ni service payant.

À la main : `studio desk JEU`, Plus, Sculpter un modèle. Les gestes : `studio/model/README.md`.

[Sommaire](../README.md#toutes-les-pages)

```
studio model DOSSIER NOM                       construit models/NOM.sculta
studio model DOSSIER NOM --against image.png   compare la silhouette à un dessin et donne les écarts en nombres
studio model DOSSIER NOM --place               écrit aussi un .rbxm : pièces, joints, collisions, poids
```

**Regarde :** `build/models/NOM-views.png`, dans le jeu. Pour commencer, prends un modèle tout fait : `studio find modele epee --add DOSSIER`. Les mots d'un fichier `.sculta` : [sculta](../sculta/README.md).

## Partir d'un dessin

1. **Mesurer** : les proportions, et la place de chaque grande partie. Un côté que l'image ne montre pas est une supposition : le dire.
2. **Les masses** : la silhouette d'abord. `--against` donne le recouvrement : bon à partir de 0,85, très bon à partir de 0,90.
3. **Les détails** : découpes, bords arrondis, pièces répétées.
4. **La peinture** : couleur par matière, usure claire sur les arêtes, creux sombres. Même graine, même dessin.

## Ce que Roblox accepte

| Limite | Valeur |
| --- | --- |
| triangles d'une pièce (`MeshPart`) | 20 000 |
| triangles d'un accessoire | 4 000 |
| plus grand côté | 2 048 studs |

`studio model` le vérifie, avec la surface fermée, trois niveaux de détail et une collision simple.

Roblox ne lit un modèle et sa texture que s'ils sont déjà envoyés. Leurs numéros restent vides, et rien n'est envoyé sans ton accord.

## Un véhicule

Ses charnières sont dans le texte (`hinge`, `slide`, `attach`, `weight`), comme dans [Char.sculta](../sculta/examples/Char.sculta). Le kit `vehicule` les fait bouger.

Pour qu'un joueur y monte avec le kit `mouvements` : une Attachment `Place` (le plancher sous le conducteur, tournée vers l'avant), au choix `Poignee`, `Marche`, `Plancher`, `Volant_D`, `Volant_G`, et le tag `Monter` sur le modèle.

## Un fichier OBJ ou GLB

`import("voiture.glb")` prend le fichier entier dans un modèle. Sans jeu, le même outil travaille seul :

```sh
build/sculta-blood eval --scene --json --out build/quai.glb,build/quai.obj < examples/quai.sculta
build/sculta-blood import build/quai.obj --json --out build/copie.glb
build/sculta-blood check build/quai.obj --json --kind meshpart
```

Un corps avec des os : [RIG](RIG.md).
