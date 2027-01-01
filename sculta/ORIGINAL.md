# What Sculta does, and what we have

Read on 1 January 2027 at revision `36d0cfe89252ebdfd3bd8918f3783af2e897d275`: version 0.6.0, 197 000 lines of Rust, [MIT](https://github.com/wrong-nebula/sculta/blob/36d0cfe89252ebdfd3bd8918f3783af2e897d275/LICENSE). The part we had came from 0.4.7.

Measured before this work: of the 1861 texts found in its tests, guides and examples, 879 make a shape when read alone by its own program. We refused 393 of them, and measured no surface for 169 others.

| What Sculta does | For Roblox? | Before | Now |
|---|---|---|---|
| Language: names, `def`, lists, `if`, `;`, `assert`, `del`, `checkpoint`, text joins, 30 functions | yes | most | |
| Shapes: box cyl cone sphere icosphere torus pipe revolve tube arc_tube sweep loft thread gear | yes | yes, without holes in `gear`, loft of two different outlines | |
| Shapes: ellipsoid capsule text3d facets sheet heightfield hull merge bevel_gear worm nurbs_surface | yes | none | |
| Flat drawing: `rect2d circle2d ellipse2d slot2d regpoly2d superellipse lens`, `fillet2d chamfer2d offset2d union2d cut2d intersect2d` | yes | one | |
| `add cut intersect` with lists | yes | yes, exact | |
| `smooth_add smooth_cut smooth_intersect` | yes: bodies, rocks | none | |
| `shell solidify subsurf remesh repair bisect imprint grid_on offset` | yes | none | |
| `deform`: bend twist taper shear curve lattice noise; `map_surface` | yes | half, with other words | |
| Sides and faces by name: `vertical top_rim outer_rim seam between(a,b) slope` … | yes | half | |
| `mat` with light, glass, two sides; `vcolor`; `box_uv unwrap` | yes | half | |
| `tangents`, `decal_anchor`, `camera light sun` | no: Roblox makes its tangents, its decals and its lights | no | |
| `inst`, `group` with pivots, `pivot`, `load_scene` | yes | half | |
| Questions: `clearance section volume grounded connected swing_clear slide_clear features` | yes: a door that turns, a wheel that touches | none | |
| `lint`, thin walls, pieces that float or go through each other | yes | none | |
| `render` from any side, in wires, cut in half, with a ruler; `draw` | yes | one side | |
| `inspect`, `convert`: read STL PLY OFF VOX DAE 3MF FBX, flat SVG and DXF | yes: to bring a model in | OBJ, GLB | |
| A session that keeps the scene, `undo`, MCP | yes: the window | none | |
| Write STEP, 3MF, AMF, USD, X3D, WRL, JPEG, Blender | no: Roblox reads none of them | no | |
| Programs beside it: `sculta-print`, `-cad`, `-fem`, `-sheet`, HTTP server, WebAssembly, Python | no: printing, machining, strength of metals | no | |
