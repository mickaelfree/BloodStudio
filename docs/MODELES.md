# Du dessin au modèle 3D peint, en Blood

But : partir d'une image ou d'une phrase et obtenir un modèle prêt pour Roblox, en minutes, avec le moins de texte possible à écrire. Ni Blender, ni service payant.

```
studio model DOSSIER NOM                       construit models/NOM.sculta : forme, peinture, contrôles, 4 vues
studio model DOSSIER NOM --against image.png   compare la silhouette au dessin et donne les écarts en nombres
```

## Étapes

1. **Mesurer le dessin** : vue, proportions, place de chaque grande partie en parts de la longueur totale. Un côté que l'image ne montre pas est dit « supposé ».
2. **Masses** : la silhouette doit passer avant tout détail (recouvrement 0,85, puis 0,90).
3. **Détails** : découpes nettes, bords cassés ou arrondis, pièces répétées.
4. **Dépliage et peinture** : chaque face a sa place dans la texture ; couleur par matière, dégradé, usure claire sur les arêtes, creux sombres, traits de pinceau. Dessinée par du Blood, graine fixe.
5. **Contrôles Roblox** : 20 000 triangles au plus par MeshPart, surface fermée, pas de face retournée, pivot et taille justes, niveaux de détail, collision simple.

Les découpes sont exactes. La forme approchée par petits cubes ne sert plus que de secours, et l'outil le dit.

## Dans un jeu

Roblox ne lit un modèle et sa texture que s'ils sont déjà envoyés : leurs numéros restent vides et rien n'est envoyé sans l'accord du propriétaire. L'aperçu de Blood Studio montre les fichiers du disque.

Un véhicule a ses charnières dans le texte (`hinge`, `slide`, `attach`, `weight`) : [`sculta/examples/Char.sculta`](../sculta/examples/Char.sculta). `studio model JEU NOM --place` écrit ses pièces, joints, collisions et poids dans un `.rbxm` ; le kit `vehicule` les fait bouger.

Pour qu'un joueur y monte avec le kit `mouvements` : une Attachment `Place` (le plancher sous le conducteur, tournée vers l'avant), au choix `Poignee`, `Marche`, `Plancher`, `Volant_D`, `Volant_G`, et le tag `Monter` sur le modèle.
