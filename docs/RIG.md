# Des corps avec des os, en fichier GLB

Pour un corps de joueur Roblox, prends plutôt [ANIMATIONS](ANIMATIONS.md). Ici : un corps à quatre pattes, une machine à jambes, ou un corps à emporter dans un autre logiciel.

[Sommaire](../README.md#toutes-les-pages)

```sh
build/sculta-blood rig biped --json --lods --out build/biped.glb --preview build/walk.png --clip walk
build/sculta-blood rig quadruped --json --out build/quadruped.glb
build/sculta-blood rig walker --json --out build/walker.glb
build/sculta-blood weights biped --json --override "0 head 1"
build/sculta-blood animate walker --clip grab --time 0.5 --preview build/grab.png
```

Trois corps : `biped`, `quadruped` et `walker`, une grande machine à quatre jambes. Chacun a ses os, ses poids et six mouvements : `walk`, `run`, `jump`, `fall`, `grab` (monter sur un véhicule) et `down` (à terre). `--lods` écrit trois niveaux de détail sur le même squelette.

Le même corps en texte, dans un fichier `.rig` :

```
kind biped
bone root - 0 0 0 0 0 0.2
bone hips root 0 0 0.9 0 0 1.0
attach weapon_r hips 0.1 0 0
override 0 hips 1
clip walk
clip grab
```

`override POINT OS POIDS` remplace le calcul pour un point de la surface.

`node tools/validate_gltf.mjs build/biped.glb` demande un avis au validateur officiel. S'il n'est pas installé, la réponse est `"skipped":true` : rien n'a été vérifié.
