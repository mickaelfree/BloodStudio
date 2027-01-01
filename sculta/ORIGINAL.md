# What Sculta does, and what we have

Read on 1 January 2027 at revision `36d0cfe89252ebdfd3bd8918f3783af2e897d275`: version 0.6.0, 197 000 lines of Rust, [MIT](https://github.com/wrong-nebula/sculta/blob/36d0cfe89252ebdfd3bd8918f3783af2e897d275/LICENSE). The part we had came from 0.4.7. Nothing of it runs here: the numbers of `original/cases.txt` come from its own WebAssembly, run once beside ours.

**The proof.** Its tests, guides, benches and examples hold 1861 texts. 879 make a shape when read alone by its own program. Before this work we gave the same shape for 310 of them. Now: **846 of 879**, each box within 0.2 % of its diagonal, volume and surface within 1 %. The 33 others are in the same file with the reason, and the test counts them. `blood test` replays all 879 each time (`src/original_tests.blood`). In 21 texts with groups and pivots, the GLB of both puts the parts at the same places and turns them around the same ones, but for the places of `scatter`, told in the table, and boxes that the original makes from one box.

![The original above, ours below](original/side.png)

| What Sculta does | For Roblox? | Here | Proof |
|---|---|---|---|
| Language: names, `def`, lists, lambdas, slices, `if`, `;`, `assert`, `del`, `checkpoint`, text joins, numbers, `did you mean` | yes | done | `original_tests`, `lang_tests` |
| Shapes: box cyl cone sphere icosphere torus pipe revolve tube arc_tube sweep loft thread gear | yes | done | the same, `words` |
| Shapes: ellipsoid capsule text3d facets sheet heightfield hull merge bevel_gear worm nurbs_surface conform | yes | done; `heightfield` also takes a grey picture (16 bits too), a table or a map grid, and cuts it in tiles | the same, `src/heights_tests.blood` |
| Flat drawing: `rect2d` … `lens`, `fillet2d chamfer2d offset2d union2d cut2d intersect2d` | yes | done, exact | the same |
| `add cut intersect` with lists | yes | done, exact: none of the 879 texts and none of our 136 models falls back to small cubes | `exact_tests` |
| `smooth_add smooth_cut smooth_intersect` | yes: bodies, rocks | done | `original_tests` |
| `shell solidify subsurf remesh repair bisect imprint grid_on offset` | yes | done; our `remesh` keeps sharp sides, so it is not the same skin | the same |
| `deform`: bend twist taper shear curve lattice noise; `map_surface` | yes | done | the same |
| `bevel` and its 20 ways to choose sides | yes | done; too wide, it is made narrower and said. Missing: a third bevel on a rim that two others took away | `bevel_tests` |
| `mat` with light, glass, two sides; `vcolor`; `box_uv unwrap` | yes | done | `paint_tests` |
| `decal_anchor` | yes: a number, a sign, a screen that a game changes | done, also `decal`, with its picture, on copies and wheels too | `src/stickers_tests.blood` |
| `tangents`, `intent`, `camera light sun` | no: Roblox makes its tangents and its lights | read, and left aside | `words` |
| `inst`, `scatter`, `pivot`, `group`, `load_scene` | yes | done. Copies share one shape: 50 stones weigh 27 304 bytes in a GLB, 27 324 there. Groups go one in the other, with the same tree and pivots in the GLB; the object of `house/roof` is called `house_roof` and held by `house`. `scatter` follows the same law with other places when the faces are in another order | `glb_tests` |
| Questions: `clearance section volume grounded connected swing_clear slide_clear features` | yes: a door that turns, a wheel that touches | done | `original_tests` |
| `lint`, thin walls, pieces that float or go through each other | yes | done | `lint`, `--critique` |
| `render` from any side, in wires, cut in half, with a ruler; `draw` | yes | done | `preview_tests`, the picture above |
| `inspect`, `convert`: read STL PLY OFF VOX DAE 3MF FBX glTF OBJ GLB, flat SVG and DXF | yes: to bring a model in | done. GLB glTF FBX DAE OBJ STL PLY by `studio/fbx`; OFF VOX 3MF SVG DXF here. Skeletons and movements: `studio rig` | `formats_tests`, `received_tests`, `studio/fbx` |
| A session that keeps the scene, `undo` | yes: the window | done, `serve` | `serve_tests` |
| `spec`, help by word | yes: for who writes the text | done, `words`; each example is run by a test | `extra_tests` |
| `text3d` with a TTF font | a little | done: same volume and same points as the original on four fonts; a sign the font has not is refused, `.otf` too | `src/fonts_tests.blood` |
| Dialect `compact` | no: a second way to write the same | the part we had, no more | `integration_tests` |
| MCP server | yes | the studio has its own, `studio mcp` | |
| Write STEP, 3MF, AMF, USD, X3D, WRL, JPEG, Blender | no: Roblox reads none of them. We write GLB OBJ STL PLY OFF PNG SVG and `.mesh` | no | |
| Programs beside it: `sculta-print`, `-cad`, `-fem`, `-sheet`, HTTP server, WebAssembly, Python, notebooks | no: printing, machining, strength of metals | no | |
| Render with a graphics card, studies of models that write Sculta | no: nothing a game gets | no | |

## Past the original, for Roblox

| What | Measured | Proof |
|---|---|---|
| Pictures that are not pulled (`render --mode checker`, `pull` in `NAME.json`) | worst 1 % of the surface, 1 is a square: ball 1.54 → 1.12, ring 1.62 → 1.09 | `extra_tests` |
| `detail(fine)`: the relief of a detailed shape in `NAME-normal.png` | against a dome whose slope is known: under 0.04 of a unit way | `extra_tests` |
| `along(path, n= or step=)`: fences, chains, stairs | count and ends | `extra_tests` |
| A skeleton in a body made by someone else: `rig biped --mesh body.glb` | hands that hang beside the legs: no weight from a leg, there was before | `extra_tests` |
| Lighter levels that keep their outline | at most 2 % away, 10 % of volume, or it refuses | `received_tests` |
| Collision boxes | boxes / volume of 29 models: 1.66 → 1.46, six at most | `NAME.json` |
| `hinge slide attach weight` | pieces that move in the game | `joints_tests` |

## Time, memory, size

The same machine, one run from nothing, `eval --scene`. The original is its WebAssembly.

| Model | Before | Now | Original |
|---|---|---|---|
| small: the tank, 26 parts | 22 ms, 14 MB | 15 ms, 14 MB | its words stop it |
| medium: a plate, 100 holes, two bevels, 15 000 triangles | 3.4 s, 14 MB | **176 ms**, 15 MB; in `serve`, 60 ms when the last bevel changes, 184 ms when all the holes do | 308 ms |
| large: 361 holes, 36 000 triangles | over 90 s | 0.7 s, 37 MB | 0.64 s |
| large: softened four times, 42 000 faces | word not known | 252 ms, 63 MB | 4.8 s |
| a body of nine shapes that melt together | word not known | 1.0 s, 14 MB | 3.3 s |
| the tank in `serve`, one number changed | 22 ms | 3 to 4 ms | |
| the program, with the one reader of the studio | 2.8 MB | 4.7 MB | 197 000 lines |
