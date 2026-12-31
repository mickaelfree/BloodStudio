# Mesh pipeline

ScultaBlood (`build/sculta-blood`) evaluates models, runs voxel CSG, imports OBJ/GLB, writes UVs, and checks Roblox triangle budgets. The optional Blender path below is independent.

```sh
python3 tools/build_sculta.py
sculta-blood eval --scene --json --out model.glb,model.obj < model.sculta
sculta-blood import model.obj --json --out round.glb
sculta-blood check model.obj --json --kind meshpart
sculta-blood rig biped --json --lods --out biped.glb
```

Skeletons, clips and animated glTF are documented in [RIG.md](RIG.md).

# Mesh pipeline (optional Blender)

BloodStudio can clean, decimate, and export meshes for Roblox with a local
Blender install. The path is optional. The rest of the studio does not depend
on Blender, and this pipeline never uploads assets or changes repository
visibility.

## Commands

From the repository root:

```sh
python3 tools/mesh_pipeline.py blender-status
python3 tools/mesh_pipeline.py blender --in mesh.obj --out mesh.fbx --cleanup
python3 tools/mesh_pipeline.py blender --in mesh.obj --out mesh.obj --decimate 0.5 --tris 20000
```

`tools/mesh_pipeline.py` is ordinary system Python. It locates Blender with the
`BLENDER` environment variable, then `PATH`. When Blender is present it runs:

```sh
blender -b --python tools/blender_roblox.py -- --in PATH --out PATH
```

Supported inputs are OBJ, GLB, glTF, FBX, and STL. Output format follows the
`--out` extension and must be `.fbx` or `.obj`. Existing outputs are kept unless
`--force` is passed. Input files larger than 32 MiB are rejected. The Blender
process is limited to 120 seconds.

`--cleanup` merges vertices by distance, recalculates normals, triangulates
n-gons, and removes loose geometry. `--decimate RATIO` and `--tris N` use the
Decimate collapse modifier. Transforms are applied and scale is frozen before
export.

FBX export is binary, mesh-only, and applies modifiers. Axes are **-Z forward**
and **Y up**, which Roblox importers accept. The Blender script prints one JSON
line such as `{"ok":true,"tris":12,"verts":8,"out":"mesh.fbx"}`.

## Skip behaviour

If Blender is not installed, `blender-status` reports `"available": false` and
the `blender` command prints
`{"ok":true,"skipped":true,"reason":"blender not installed"}` and exits 0.
Tests cover that skip with `shutil.which`, so a machine without Blender still
passes.

## Roblox limits

Keep exported meshes inside the usual Roblox caps before import:

| Limit | Value |
| --- | --- |
| MeshPart triangles | 20,000 |
| Accessory triangles | 4,000 |
| Maximum extent | 2,048 studs |

Use `--tris 20000` (or `--tris 4000` for accessories) when a source mesh is
denser than those caps. Check scale in studs after import; this pipeline does
not convert units beyond applying object transforms.
