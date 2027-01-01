# ScultaBlood for BloodStudio

This standalone Blood 0.0.29 executable implements a subset of [Sculta v0.4.7](https://github.com/wrong-nebula/sculta/tree/72f85d57e766fcaab7cf7d23e638c77cd653566a) by the Sculta contributors. The adapted parser, compact dialect, geometry, mesh checks, exporters and tests in this directory retain [GPL-3.0-or-later](LICENSE). BloodStudio itself uses GPL-3.0-only.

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

The text names solids, one on each line, and sends them through operations with `|`. `import("file.obj")` and `import("file.glb")` work unless `--no-fs` is set; a file is looked for beside the text, then where the program runs. `--files FOLDER`: only files of that folder, for a text from someone else.

## From one text to a painted model

```sh
sculta-blood make examples/models/Pistolet.sculta -o build/pistol
sculta-blood make sword.sculta -o build/sword --against drawing.png --from front
```

`make` writes `NAME.mesh` (Roblox shape file with its levels of detail), `NAME-color.png`, `-rough`, `-metal` and `-glow`, `NAME.glb` with its colours, roughness, metal and glow, each piece under the one that holds it, and `NAME.json`: sizes, pivot, collision boxes (one cylinder for a wheel), pieces and joints, problems. Roblox numbers stay empty in it. It replaces its own earlier files, and ends with 2 when something is wrong. `studio/model` draws the result.

Each object has three levels: the whole shape, half of it, and a light one between a tenth and a quarter. The light one is the smallest that keeps 98 % of its outline from the front, the side and the top; when none does, it is the one closest to a quarter. Its picture is the same, pulled a little at the edges of its patches. `outline_kept` in `NAME.json` says what each level keeps.

`--against` lays the outline of the model over the one of a drawing, brought to the same length. It prints the overlap, then where the model is too high or too low, in the unit of the text, and writes `NAME-against.png`: grey for both, red for the drawing alone, blue for the model alone. A transparent or plain background works best.

| Words | What they do |
|---|---|
| `box cyl cone pipe sphere icosphere torus tube arc_tube sweep revolve loft gear thread` | shapes; `at=`, `rot=` |
| `extrude2d(points, h=, holes=, plane="xy"\|"xz"\|"yz")` | a flat outline with a thickness |
| `add cut intersect`, with `at=[...]` | exact; a list `[a, b]` is a union |
| `bevel(w)`, `bevel("top", w)`, `round(w)` | `all sharp inner vertical along_x along_y top bottom left right front back rims` |
| `inset(faces, by, depth, mat=)`, `extrude(faces, d)` | panels and hollows |
| `array radial mirror flip taper twist bend noise map_surface` | repeat and deform |
| `move rot scale align on align_z0` | place |
| `mat(name, color=(r,g,b), metal=, rough=, glow=, wear=, along=, faces=)` | steel iron dark gold bronze white wood bark leather rubber stone leaf gem glow, or any name with a colour |
| `group("Lid")`, `pivot(x,y,z)` | an object of its own, and where it turns |
| `hinge(name, on=, axis=, at=, low=, high=, speed=)` | the group `name` turns on the group `on`; degrees, and degrees by second. Without limits it turns for ever. `at=`: where its pivot goes; a list of places puts the same piece many times, `Roue1`, `Roue2`… |
| `slide(name, on=, axis=, at=, low=, high=, speed=)` | the same along a line, in studs |
| `attach(name, on=, at=, look=)`, `weight(name, mass)` | a place fixed on a piece; what a piece weighs in Roblox (without it, that of its plastic volume) |
| `def f(a, b=1) = ...`, `[f(i) for i in range(5) if i != 2]`, `x if a > b else y`, `rand(low, high, i)` | rules and repeats |
| `paint(size=1024, seed=1, strokes=1, edges=1, dark=1, shade=1, grain=1, scale=1)` | how strong the brush is |

Names that start with `_` stay hidden. A mistake is given with its line. Lengths are studs, X to the right, Z up, the front towards -Y.

A vehicle looks towards +Y, which is the front (-Z) of Roblox. [examples/Char.sculta](examples/Char.sculta) is a tank: hull, turret, gun that lifts and recoils, fourteen wheels from two shapes. [studio/model](../studio/model/README.md) makes a place of Roblox from it, and the kit `vehicule` moves it in a game.

Cuts are exact, faces that touch included. When one fails the shape is made of small cubes, and the tool says so. A shape that goes through itself has no exact cut: `noise` checks this and uses less.

The painting puts each face in its own place of the picture, then gives each matter its colour, a gradient, hollows found with rays, light worn edges, and brush strokes. It only depends on the text.

## A file from elsewhere

`import("car.glb")` on a line of its own takes the whole GLB: each object becomes a group with its name, its pivot and the object that holds it. `make` paints them with the numbers and the pictures of the file: no brush, no worn edges. `mat(...)` paints one of them our way.

```
import("car.glb", without="FrontWheel")
hinge("RearWheel", on="Body", axis="x")
New = cyl(0.7, 0.5, 24, axis="x") | mat("rubber") | move(1.7, 1.9, 0.7) | group("FrontWheel") | pivot(1.7, 1.9, 0.7)
```

- `only="A B"` and `without="A B"` choose objects. `at=` and `rot=` place them all; `move rot scale mat color` also keep them apart. Any other word, such as `group("All")`, makes one shape of them, without a cut.
- An object that another one holds in the file stays fixed on it (`"kind":"fixed"`), unless a `hinge` or a `slide` says more.
- Names keep only letters, numbers, `-` and `_`. Every change is said.
- Corners at the same place are one point, as the surface is: a closed shape is seen closed. Normals of the file are kept until its surface changes.
- Left out, and said: skeletons, movements, morph targets, cameras, objects without shape, normal and occlusion pictures, corner colours, extensions. Light does not go through a matter in `make`. A turn of an object is put in its points: its axes are those of the world.
- Refused, with the reason: packed shapes (Draco, meshopt), sparse accessors, pictures outside of the file, more than 64 MiB or a million points. An OBJ has no pivots: its objects become one, and this is said.

## Mesh files

Dedicated commands import or check a mesh file. `import` and `prepare` write a GLB with every object, parent, pivot, matter and picture, and `--json` lists them with what was left out:

```sh
sculta-blood import model.obj --json --out model.glb
sculta-blood check model.obj --json --kind meshpart
sculta-blood prepare model.obj --json --kind accessory --out ready.obj
```

`limit_tris(n)` and `prepare` take away the points that show least, measure what is left against the first shape, and say it: how far the two are at worst, and how much the volume changed. Past **2 % of the longest diagonal** or **10 % of the volume** they refuse, as when the shape would open or tear (`MOST_GAP` and `MOST_VOLUME` in `src/loss.blood`). They never put boxes in place of a shape; `boxify` does, when asked. `decimate(cell)` says its loss and does not refuse. The distance is measured on at most 6000 places of each surface.

Roblox MeshPart checks use a 20,000 triangle cap, 4,000 for accessories, and 2,048 studs per axis. The opaque RGB preview uses flat triangle lighting, an orthographic view and a depth buffer. Its 64–2048 pixel square PNG is specific to BloodStudio. It does not reproduce the upstream renderer's lighting or transparency. GLB keeps materials, UVs and mesh geometry. The separate Roblox adapter approximates curved objects with blocks. Optional Blender cleanup lives in `tools/mesh_pipeline.py` and is skipped when Blender is absent.

Skeletons, skin weights, locomotion clips, attachment points and three LODs are described in [docs/RIG.md](../docs/RIG.md):

```sh
sculta-blood rig biped --json --lods --out biped.glb --preview walk.png --clip walk
sculta-blood weights walker --json
sculta-blood animate quadruped --clip grab --preview grab.png
```
