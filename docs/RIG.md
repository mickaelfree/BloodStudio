# Skeletons and animation

ScultaBlood can bind a mesh to a skeleton, paint skin weights, author clips, keep that skeleton through three LODs, and export animated glTF 2.0.

```sh
python3 tools/build_sculta.py
build/sculta-blood rig biped --json --lods --out biped.glb --preview walk.png --clip walk
build/sculta-blood rig quadruped --json --out quadruped.glb
build/sculta-blood rig walker --json --out walker.glb
build/sculta-blood weights biped --json --override "0 head 1"
build/sculta-blood animate walker --clip grab --time 0.5 --preview grab.png
```

Built-in templates are `biped`, `quadruped` and `walker` (a large four-leg walker). Each template ships a simple original block figure, a named bone hierarchy, bind pose, automatic inverse-distance weights with four influences, and procedural clips: `walk`, `run`, `jump`, `fall`, `grab` (climb onto a vehicle) and `down` (knocked down). Attachment points cover weapons, effects and mount sockets.

A `.rig` document can declare the same data:

```
kind biped
bone root - 0 0 0 0 0 0.2
bone hips root 0 0 0.9 0 0 1.0
attach weapon_r hips 0.1 0 0
override 0 hips 1
clip walk
clip grab
```

`override VERTEX BONE WEIGHT` replaces the automatic influences of one vertex. `--lods` writes three meshes that share the skeleton. The GLB contains `skins`, joint nodes, inverse-bind matrices, `JOINTS_0` / `WEIGHTS_0`, animation samplers and clips. Validate with the Khronos validator:

```sh
node tools/validate_gltf.mjs biped.glb
```

The same operations are available from the Agents CLI and MCP tools `sculta_rig`, `sculta_weights` and `sculta_animate`. Nothing is uploaded.
