# ScultaBlood for BloodStudio

This standalone Blood 0.0.26 executable implements a subset of [Sculta v0.4.7](https://github.com/wrong-nebula/sculta/tree/72f85d57e766fcaab7cf7d23e638c77cd653566a) by the Sculta contributors. The adapted parser, compact dialect, geometry, mesh checks, exporters and tests in this directory retain [GPL-3.0-or-later](LICENSE). BloodStudio itself uses GPL-3.0-only.

On 30 December 2026 we adapted the BloodStudio × Sculta prototype. We removed its Rust fallback, host FFI and separate MCP backend. This edition adds an independent isometric software preview in Blood, bounded file reads, and exclusive creation of exported files. There is no runtime dependency on Sculta or Rust.

Build from the repository root with `python3 tools/build_sculta.py`. This runs Blood checking, linting, and native unit tests before replacing the local release executable. In a fresh output directory, pass the same model on stdin to both commands.

```sh
cat > deck.sculta <<'MODEL'
Deck = box(8,3,1) | color(0.5,0.2,0.8)
Mast = cylinder(0.3,4,24,at=(0,0,2.5)) | color(0.2,0.7,1)
MODEL
sculta-blood eval --strict --no-fs --scene --json --out model.glb,model.obj < deck.sculta
sculta-blood render --strict --no-fs --scene --view iso --size 768 --out preview.png < deck.sculta
```

Use the executable in `build/` or put it on PATH. The CLI accepts at most 256 KiB of UTF-8. It rejects unsupported syntax before writing output. Output files must be new. For multi-file exports use a private empty staging directory and consume the results only on success. A filesystem error may leave earlier outputs in the staging directory.

The parser supports named solids, transformations, colors, mesh booleans (`union`, `difference`, `intersection`), UV projection, and low-poly helpers (`triangulate`, `weld`, `decimate`, `limit_tris`, `boxify`, `prepare`). `import("file.obj")` and `import("file.glb")` work unless `--no-fs` is set. Dedicated commands import or check a mesh file:

```sh
sculta-blood import model.obj --json --out model.glb
sculta-blood check model.obj --json --kind meshpart
sculta-blood prepare model.obj --json --kind accessory --out ready.obj
```

Roblox MeshPart checks use a 20,000 triangle cap, 4,000 for accessories, and 2,048 studs per axis. Voxel CSG is approximate. The opaque RGB preview uses flat triangle lighting, an orthographic view and a depth buffer. Its 64–2048 pixel square PNG is specific to BloodStudio. It does not reproduce the upstream renderer's lighting or transparency. GLB keeps materials, UVs and mesh geometry. The separate Roblox adapter approximates curved objects with blocks. Optional Blender cleanup lives in `tools/mesh_pipeline.py` and is skipped when Blender is absent.

Skeletons, skin weights, locomotion clips, attachment points and three LODs are described in [docs/RIG.md](../docs/RIG.md):

```sh
sculta-blood rig biped --json --lods --out biped.glb --preview walk.png --clip walk
sculta-blood weights walker --json
sculta-blood animate quadruped --clip grab --preview grab.png
```
