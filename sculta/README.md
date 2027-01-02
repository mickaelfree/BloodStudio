# ScultaBlood for BloodStudio

This standalone Blood 0.0.29 executable does what [Sculta 0.6.0](https://github.com/wrong-nebula/sculta/tree/36d0cfe89252ebdfd3bd8918f3783af2e897d275) does for a Roblox game, and a little more. Sculta is MIT, by wrong-nebula and the Sculta contributors; its texts and their numbers are in [original](original/LICENSE). [ORIGINAL.md](ORIGINAL.md) is the full table: each thing it does, whether a game needs it, what we have, and the proof. The code of this directory is [GPL-3.0-or-later](LICENSE); BloodStudio itself uses GPL-3.0-only, and so does the program, which holds `studio/fbx`.

Nothing of Sculta or Rust is installed or called. File reads are bounded, and exported files must be new.

Build from the repository root with `make sculta`. This runs Blood checking, linting, and native unit tests before replacing the local release executable. In a fresh output directory, pass the same model on stdin to both commands.

```sh
cat > deck.sculta <<'MODEL'
Deck = box(8,3,1) | color(0.5,0.2,0.8)
Mast = cylinder(0.3,4,24,at=(0,0,2.5)) | color(0.2,0.7,1)
MODEL
sculta-blood eval --strict --no-fs --scene --json --out model.glb,model.obj < deck.sculta
sculta-blood render --strict --no-fs --scene --view iso --size 768 --out preview.png < deck.sculta
```

Use the executable in `build/` or put it on PATH. The CLI accepts at most 256 KiB of UTF-8. It rejects unsupported syntax before writing output. Output files must be new. For multi-file exports use a private empty staging directory and consume the results only on success. A filesystem error may leave earlier outputs in the staging directory.

`sculta-blood words` prints the whole language on one page, `words bevel` one word with an example that runs, `words --json` all of it for a program.

The text names solids, one on each line, and sends them through operations with `|`. `import("file.obj")` and `import("file.glb")` work unless `--no-fs` is set; a file is looked for beside the text, then where the program runs. `--files FOLDER`: only files of that folder, for a text from someone else.

## From one text to a painted model

```sh
sculta-blood make examples/models/Pistolet.sculta -o build/pistol
sculta-blood make sword.sculta -o build/sword --against drawing.png --from front
sculta-blood pieces tank.sculta                 pieces, pivots and joints alone, in JSON, without painting: what a game asks at each build
```

`make` writes `NAME.mesh` (Roblox shape file with its levels of detail), `NAME-color.png`, `-rough`, `-metal` and `-glow`, `-normal` after `detail`, `NAME.glb` with its colours, roughness, metal and glow, each piece under the one that holds it, and `NAME.json`: sizes, pivot, collision boxes (one cylinder for a wheel), pieces and joints, problems. Roblox numbers stay empty in it. It replaces its own earlier files, and ends with 2 when something is wrong. `studio/model` draws the result.

Each object has three levels: the whole shape, half of it, and a light one between a tenth and a quarter. The light one is the smallest that keeps 98 % of its outline from the front, the side and the top; when none does, it is the one closest to a quarter. Its picture is the same, pulled a little at the edges of its patches. `outline_kept` in `NAME.json` says what each level keeps.

`--against` lays the outline of the model over the one of a drawing, brought to the same length. It prints the overlap, then where the model is too high or too low, in the unit of the text, and writes `NAME-against.png`: grey for both, red for the drawing alone, blue for the model alone. A transparent or plain background works best.

| Words | What they do |
|---|---|
| `box cyl cone pipe sphere icosphere ellipsoid capsule torus tube arc_tube sweep revolve loft gear bevel_gear worm thread sheet nurbs_surface heightfield facets text3d hull merge conform` | shapes; `at=`, `rot=` |
| `rect2d circle2d ellipse2d slot2d regpoly2d superellipse lens`, `union2d cut2d intersect2d fillet2d chamfer2d offset2d` | flat drawings, for `extrude2d(drawing, h=)` |
| `add cut intersect`, with `at=[...]`; `smooth_add smooth_cut smooth_intersect` | exact; a list `[a, b]` is a union. The others melt the shapes together |
| `bevel(w)`, `bevel("top", w, segs=2)` | `sharp all vertical horizontal top bottom left right front back inner outer_rim top_rim rims along_x along_y seam between(a,b) on(face) sharp:45` |
| `inset(faces, by, depth, mat=)`, `hollow(faces, by, depth)`, `extrude(faces, d)`, `imprint(drawing, faces=)`, `grid_on(face, du=, dv=)` | panels, hollows with straight walls, drawn faces, bars |
| `shell solidify offset subsurf remesh repair bisect` | hollow, thicker, larger, softer, one skin, mended, cut in half |
| `array radial(n, r, at=) mirror flip inst scatter along(path, n= or step=)` | repeat; `along` puts copies on a path, their x ahead |
| `taper twist bend noise deform(mode, …) map_surface(shape, mode="project"\|"wrap"\|"radial")` | deform |
| `move rot scale align align_z0 on`, `turn(axis, degrees, at=)` | place; `turn` goes around the middle of the shape |
| `mat(name, color=(r,g,b), metal=, rough=, glow=, wear=, along=, faces=, fade=(r,g,b), picture="x.png", tile=4)`, `vcolor` | steel iron dark gold bronze white wood bark leather rubber stone leaf gem glow, or any name with a colour |
| `detail(fine, reach=)` | the relief of a detailed shape, kept as a picture on this one; write it last |
| `group("Lid")`, `pivot(x,y,z)` | an object of its own, and where it turns |
| `hinge(name, on=, axis=, at=, low=, high=, speed=)` | the group `name` turns on the group `on`; degrees, and degrees by second. Without limits it turns for ever. `at=`: where its pivot goes; a list of places puts the same piece many times, `Roue1`, `Roue2`… |
| `slide(name, on=, axis=, at=, low=, high=, speed=)` | the same along a line, in studs |
| `attach(name, on=, at=, look=)`, `weight(name, mass)` | a place fixed on a piece, or on each place of a shape when `on=` names the shape; what a piece weighs in Roblox (without it, that of its plastic volume) |
| `hinge(…, turn=[0,180], names=["Gun1","Gun2"])` | for each place of `at=`, the degrees the piece is turned at rest, and its name |
| `hit(name, at=, size=)` | the boxes that stop a body, in place of the ones found; lists give many. They are where the group is drawn, and follow each of its places. `hit(name)` alone: nothing stops a body |
| `tag(name)` | a tag of CollectionService on the whole model, as `tag("Conduire")` for the kit `vehicule` |
| `attribute(name, key, value)` | a number or a text that a script reads on the piece; on a shape with many places, on each one, unless a line says another value for one of them; `attribute("", "Speed", 60)` is on the whole model |
| `tint(name, (r,g,b))` | a colour laid on the picture of the group, `SurfaceAppearance.Color` in Roblox: a game changes it without another picture. Paint the group nearly white |
| `clearance swing_clear slide_clear grounded connected section_area volume size_x`, with `assert` | questions: the text stops with its line when one is not true |
| `def f(a, b=1) = ...`, `[f(i) for i in range(5) if i != 2]`, `x if a > b else y`, `rand(low, high, i)` | rules and repeats |
| `paint(size=1024, seed=1, strokes=1, edges=1, dark=1, shade=1, grain=1, scale=1)` | how strong the brush is |

`text3d("Épée", 1, 0.2, font="title.ttf")` writes with a TrueType font laid beside the text: accents, small letters, holes. The size is that of the font, a little more than a capital; the middle of the word is at 0 on the three axes, when the letters drawn here stand on 0. `segs=` is the count of points for a curve, 4 if not said. No font comes with the program: use one whose licence lets you put its shapes in a game. `.otf` fonts are refused.

`decal("plate", size=(2, 1), at=(0, -4, 2), normal=front, up=z, picture="plate.png")` sticks a picture on a shape without painting it: a number, a sign, a screen that a game changes. Without `at=` it goes in the middle of that side; one number for `size` is the width, and the picture gives the height. It follows the shape when it moves, and is on each wheel or copy. `NAME.json` lists them in `decals`, each with the piece it is on, its `at look up size` and its `picture`, and `make` copies the picture beside it. `studio/model` makes a Decal of it on a thin part welded to the piece. Without `picture=` the place is kept for the game, and `render` shows it pink. It is flat: on a round surface use `mat(picture=)`. Put it after `bend`, `twist` or `noise`.

`heightfield("hill.png", size=400, height=60, cells=64)` makes a ground from a grey picture: black 0, white `height`, `size` for its long side, the top of the picture at the back. `cells` is the count on the long side; each point is the mean of what it covers. A PNG of 16 bits is read to its last bit. `.csv`, `.json` and `.asc` give the heights themselves. Above 64 cells cut it: `tile=(column, row, n)` gives one of n × n pieces, columns from the left and rows from the front, with the same points and the same light on their borders. Its collision boxes are a few flat steps: good for a mountain far away, not to walk on. A ground to walk on is made by `build/studio world`.

`inst(_Rock, at=[...], rot=, scale=, name="rock", group="Hut")` puts one shape in many places. `make` writes that shape once, with its pictures, and `NAME.json` lists each copy in `pieces` with its `turn` (where its X, Y and Z go) and its `scale`: in Roblox they have one mesh number and one set of pictures. 50 stones weigh 27 KB in a GLB instead of 1.2 MB. Each copy is a MeshPart with its own collision boxes, so a hundred small bolts cost more than one shape: `merge(inst(...))` makes one of them. `group=` names the piece that holds them; without it they stand alone.

`group("tank/turret")` is a group in another one: its object is called `tank_turret`, and it is held by `tank`, or by the nearest group above that has a shape (`"kind":"fixed"`). A `hinge("tank/turret", on="tank", …)` makes it turn instead. `NAME.json` keeps the whole `path`, and `eval --scene` writes the groups one in the other. `pivot="base"` and `"center"` count all that the group holds.

Faces by name are those of Sculta 0.6.0: `top` is every face that looks up, `max_z` only the highest one.

Names that start with `_` stay hidden. A mistake is given with its line. Lengths are studs, X to the right, Z up, the front towards -Y.

A vehicle looks towards +Y, which is the front (-Z) of Roblox. [examples/Char.sculta](examples/Char.sculta) is a tank: hull, turret, gun that lifts and recoils, fourteen wheels from two shapes. [studio/model](../studio/model/README.md) makes a place of Roblox from it, and the kit `vehicule` moves it in a game.

Cuts are exact, faces that touch included. When two surfaces lie almost on each other, the second one moves by up to 0.04 % of the size, and it is said. When nothing works the shape is made again on a grid, and the tool says so (`small_cubes` in the answers): none of the 879 texts of Sculta nor of our 136 models needs it. A shape that goes through itself has no exact cut: `noise` checks this and uses less.

The painting puts each face in its own place of the picture, then gives each matter its colour, a gradient, hollows found with rays, light worn edges, and brush strokes. It only depends on the text.

## See a model

```sh
sculta-blood render car.sculta --scene --view quad --out car.png
sculta-blood lint car.sculta
sculta-blood draw car.sculta --scene --out car.svg
```

Pictures and files show each piece where its `hinge`, `slide` or `turn=` holds it, in its `tint`; `--drawn` leaves it where the text draws it. An imported file has the colour of its picture, face by face.

`--view`: `quad iso front back left right top bottom`, or two angles such as `30,20`. `--mode`: `shaded`, `wire`, `section` (cut in half), `scale` (with a ruler), `checker` (squares of the picture: they stay squares where nothing is pulled). `lint` says what floats, goes through something, is open or too thin. `draw` gives a sheet with three sides and their sizes.

## The session of a window

`sculta-blood serve [--files FOLDER] [--unit m]` keeps the model and does again only what a change touches. One JSON question on each line, one JSON answer on each line; when `bytes` is not 0, that many raw bytes follow the line. `id`, if given, comes back.

| `do` | With | Answer |
|---|---|---|
| `text` | `text` | `parts`: for each one `name changed line group lo hi pivot triangles color matter`; `gone`, `notes`, `small_cubes`, `steps_made`, `steps_kept`, `ms` |
| `set` | `name`, `value`, `more` | the same, with another number on the line `name = 3`. `more: true` while a slider is pulled: one step for `undo` |
| `dials` | | the numbers alone on their line: `name value low high line words`, from `height = 3  # 1..10 how tall` |
| `undo`, `redo` | | as `text` |
| `shape` | `part` | `corners`, `triangles`, then the bytes: 32 for each corner (place and normal, six f32; colour, 4 bytes; roughness, metal, glow, 0), then the u32 of the triangles |
| `picture` | `size view mode part` | a PNG |
| `pick` | `from`, `way` | the part, its `line` in the text, the place, the normal and the name of the face |
| `lint`, `stats`, `forget` | | what to look at; what is kept; forget it |
| `glb`, `obj`, `stl` | `part` | the file |

A mistake answers `{"ok":false,"line":2,"error":"…"}` and keeps the model that was there. Lengths, Z up, as in the text.

## Changing a text by gestures

```sh
sculta-blood edit sword.sculta                                          what each line makes: pieces, values, settings, cost
sculta-blood edit sword.sculta --do "pull Blade top 0.5"                what would change, nothing is written
sculta-blood edit sword.sculta --do "pull Blade top 0.5" --do "round Blade sharp 0.1" --write
sculta-blood edit sword.sculta --undo                                   and --redo
```

A gesture changes the line of its piece and keeps every other byte: notes, spaces, rules. It changes the number that already says it (a length, `at=`, the last `move`, a rule's own place, a setting used nowhere else) before it adds an operation, and the same gesture at the same place changes the last one.

| Gesture | What it writes |
|---|---|
| `move PIECE X Y Z`, `turn PIECE z 30` | the place, or `move(...)`; `turn("z", 30)`, around its own middle |
| `pull PIECE FACE BY` | a length or a radius, the other side stays; else `extrude(...)` |
| `hollow PIECE FACE BORDER DEPTH`, `inset` | straight walls, or slanted ones. A depth below 0 comes out |
| `hole PIECE X,Y,Z RADIUS [DEPTH]` | `cut(cyl(...))`, straight into the face; without a depth, through |
| `round PIECE SIDE WIDTH`, `bevel` | a width of 0 takes it away |
| `row PIECE 4 2 0 0`, `ring PIECE 6 z [X,Y,Z]`, `mirror PIECE x [AT]` | `array`, `radial`, `mirror` |
| `join A B`, `cut A B` | `add(_B)`, `cut(_B)`: B stays in the text, hidden, above A |
| `paint PIECE mat=wood color=#8a5a34 fade=#f2c53d wear=0.5 picture=textures/x.png tile=4 faces=top` | its `mat(...)`, one value at a time; `color=` with nothing takes it away |
| `knob NAME VALUE`, `name PIECE STEP VALUE NAME` | a setting; a number that becomes one |
| `set PIECE STEP VALUE TEXT`, `drop PIECE STEP`, `text PIECE WORDS` | one value, one operation, the whole line |
| `add NAME WORDS`, `copy PIECE X Y Z`, `rename`, `delete` | lines. `add` on a file that is not there begins it |

`FACE` is `top bottom left right front back` or a place, `X,Y,Z`; so is `SIDE`, with the words of `bevel`. In the text a place is `near=(x,y,z)`, or a list of them, for `bevel round inset hollow extrude mat`: the closest face, or the closest side with what carries it on, such as a whole rim.

The answer is JSON: `finding` (`CHANGED WOULD_CHANGE NO_CHANGE SHOWN UNDONE REDONE`, or `REFUSED CONFLICT CHANGED_SINCE NOTHING_TO_UNDO` with status 2 and nothing written), `revision`, `changes` line by line, `lines` with their values, `cost`, and `doubled`: faces of two pieces in one plane. `--at REVISION` refuses when the text changed meanwhile, `--by NAME` signs, `--drag KEY` joins the gestures of one pull in one undo. 200 undos are kept in `.studio/` of the game. A change by hand is never taken back. `--mesh FILE` writes the faces for a program that draws them, where the text draws each piece, or in place with `--placed`, `--far` shows the lightest level.

A number on a line of its own is a setting. A note after it says how far it goes: `Height = 5  # 3 à 9 pas 0.5 : of the trunk`.

```sh
sculta-blood family tree.sculta Height=3,5,8 Seed=1,2,3,4 -o trees.png     every mix in one picture, 24 at most
sculta-blood compare sword.sculta drawing.png --from front                 the overlap with a drawing, without painting
```

## A file from elsewhere

`load("crate.fbx")` takes GLB, glTF, FBX, Collada, OBJ, STL and PLY through [studio/fbx](../studio/fbx/README.md), the one reader of the studio, packed shapes (Draco, meshopt) included; OFF, VOX and 3MF are read here. `extrude2d(drawing("logo.svg", width=2), h=0.1)` takes the filled shapes of an SVG or the closed lines of a DXF. Broken files are refused with a reason. Without normals in the file, sharp sides stay sharp.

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
- Left out, and said: skeletons, movements, morph targets (`studio rig` keeps them), cameras, objects without shape, normal and occlusion pictures. The colours of the corners are kept. Light does not go through a matter in `make`. A turn of an object is put in its points: its axes are those of the world.
- Refused, with the reason: an extension that is needed and not read, more than 64 MiB or a million points. A picture beside the file is found; one that is not there is said.

## Mesh files

Dedicated commands import or check a mesh file. `import` and `prepare` write a GLB with every object, parent, pivot, matter and picture, and `--json` lists them with what was left out:

```sh
sculta-blood import model.fbx --json --out model.glb,model.ply
sculta-blood import logo.svg --height 0.2 --out logo.glb
sculta-blood check model.obj --json --kind meshpart
sculta-blood prepare model.obj --json --kind accessory --out ready.obj
```

`limit_tris(n)` and `prepare` take away the points that show least, measure what is left against the first shape, and say it: how far the two are at worst, and how much the volume changed. Past **2 % of the longest diagonal** or **10 % of the volume** they refuse, as when the shape would open or tear (`MOST_GAP` and `MOST_VOLUME` in `src/loss.blood`). They never put boxes in place of a shape; `boxify` does, when asked. `decimate(cell)` says its loss and does not refuse. The distance is measured on at most 6000 places of each surface.

Roblox MeshPart checks use a 20,000 triangle cap, 4,000 for accessories, and 2,048 studs per axis. The opaque RGB preview uses flat triangle lighting, an orthographic view and a depth buffer. Its 64–2048 pixel square PNG is specific to BloodStudio. It does not reproduce the upstream renderer's lighting or transparency. GLB keeps materials, UVs and mesh geometry. The separate Roblox adapter approximates curved objects with blocks. Optional Blender cleanup lives in `tools/mesh_pipeline.py` and is skipped when Blender is absent.

Skeletons, skin weights, locomotion clips, attachment points and three LODs are described in [docs/RIG.md](../docs/RIG.md):

```sh
sculta-blood rig biped --json --lods --out biped.glb --preview walk.png --clip walk
sculta-blood rig biped --mesh body.glb --json --out body-rig.glb --preview walk.png --clip walk
sculta-blood weights walker --json
sculta-blood animate quadruped --clip grab --preview grab.png
```

`--mesh` (or `mesh body.glb` in a `.rig`) puts the bones of `biped`, `quadruped` or `walker` inside a body made for something else, also a `.sculta`: the arms are looked for, raised or hanging. Distances are walked through the flesh, so a hand does not pull the leg beside it. Two limbs closer than a sixtieth of the height count as one; an open surface falls back to straight distances.
