# Scene editor in Blood

Build a new, flat Workspace from a text script. The editable objects are anchored Part, SpawnLocation and Seat instances. The editor keeps a stable numeric ID for each addition, tracks the current selection and stores reversible edits. The command line emits Roblox XML to standard output only after the whole script succeeds.

## Run

From the repository root, build the editor, export a place and try a change to the second block.

```sh
make studio
build/bloodstudio --export studio/scene/examples/platform.scene > build/platform.rbxlx
printf 'select 2\nmove 0 2 0\n' | build/bloodstudio --edit build/platform.rbxlx - > build/lifted.rbxlx
build/bloodstudio --preview studio/scene/examples/platform.scene > build/platform.svg
python3 studio/scene/verify.py build/bloodstudio
```

With Rustudio installed, the integration check also opens the two example exports in isolated user directories.

```sh
python3 studio/scene/verify.py build/bloodstudio --rustudio "$(command -v rustudio)"
```

## Script language

Pass a script file or `-` for standard input. One command goes on each line. Blank lines and lines beginning with `#` are ignored. Names in scripts are single UTF-8 words. Positions and sizes are in studs.

| Command | Effect |
| --- | --- |
| `add NAME X Y Z WIDTH HEIGHT DEPTH` | Add and select a part. IDs start at 1 and never repeat. |
| `spawn NAME X Y Z WIDTH HEIGHT DEPTH` | Add an enabled, neutral SpawnLocation. |
| `seat NAME X Y Z WIDTH HEIGHT DEPTH` | Add a Seat with Disabled set to false. |
| `select ID` | Select an existing part. |
| `move DX DY DZ` | Translate the selection by a relative offset. |
| `scale FX FY FZ` | Multiply the three dimensions about the part center. All factors must be positive. |
| `turn QUARTERS` | Rotate by 0 to 3 quarter turns about Y. |
| `angle RX RY RZ` | Set the orientation in degrees, as `Orientation` in Roblox: RX above 0 lifts the front (-Z), RY above 0 turns left, RZ above 0 lifts the right side. Kept to 0.001 degree. |
| `shape WORD` | `block`, `ball`, `cylinder` (lies along X), `wedge` (low in front, full behind) or `corner`. |
| `arc RADIUS DEGREES BLOCKS [RISE [BANK]]` | Go on from the front edge of the selection in a curve: left above 0, right below. See below. |
| `ahead LENGTH [RISE]` | Go on straight from the same edge. |
| `gap LENGTH [RISE]` | Leave a hole in the track; the next piece goes on from behind it. |
| `close [RADIUS [BANK]]` | Bring the track back to its first block, without a sharp angle. |
| `join ID [RADIUS [BANK]]` | Bring the track to the back of another block, the way that block looks. |
| `stairs LENGTH RISE STEPS` | Flat steps straight on, up or down. |
| `spiral RADIUS DEGREES STEPS RISE [CORE]` | Flat steps that turn like `arc`; CORE is the width of a column in the middle, `NAME_Core`. |
| `again TIMES LINES` | Draw the last LINES lines TIMES more. |
| `rail NAME WIDTH HEIGHT [WHERE [UP [LAST]]]` | A line along the track: edge, painted line, wall, roof. |
| `posts NAME WIDTH HEIGHT DEPTH EVERY [WHERE [UP [LAST]]]` | One block every EVERY studs along the track: posts, lamps, trunks. |
| `pillars NAME WIDTH EVERY GROUND [WHERE [LAST]]` | Upright pillars from under the track to the height GROUND. |
| `row COUNT DX DY DZ` | Copy the selection in a line, COUNT in all. |
| `ring COUNT X Z [DEGREES]` | Copy the selection around the point X Z, each copy turned with the ring. |
| `hollow THICK [DOOR TALL [front back left right open]]` | Make a room of the selected block: floor, walls, roof, doors. `open`: no roof. |
| `lampe chaude`, `tourne Y 12`, `feu petit`, `enseigne dos "Forge"`… | Light, motion, fire, a sign for the selected part, in French or English. All the words: [`studio/vivant`](../vivant/README.md). |
| `shadow no` | This block throws no shadow (`CastShadow`); `shadow yes` takes it back. |
| `persistent` | Once in the file, selecting nothing: with `StreamingEnabled`, all of this map or model stays with its players, however far. In the place the group of the map is then a `Model`, and no longer a `Folder`. |
| `delete` | Remove the selection and clear focus. |
| `undo` | Restore the previous edit and its prior selection. |
| `redo` | Reapply the undone edit. A new edit discards redo history. |

`arc` and `ahead` draw a track. Its first block gives the name, width, height, colour, material and shape, so paint it first. RADIUS is at the middle of the track and at least half its width. RISE is the whole climb. BANK leans into the turn: fully in the middle third of the arc, coming from flat and back to it in the two others, so an arc always begins and ends flat.

Each block of a track remembers where it ends: after `select`, `undo` or `redo`, the next piece starts exactly there. A block that is moved, turned or written out one by one (a saved place, a file changed by `studio change`) has forgotten it, and the next piece follows the block itself, half a step short of the curve. The track goes on from the side that one walks on, and from the low edge of a wedge.

The blocks are flat, so a curve has limits. On level ground their outer corners meet. When it climbs, the edge has a step at each joint of `width x slope x tan(half a step)`; when it leans, of about `width x BANK x 3 / (115 x BLOCKS)`. Twice the blocks, half the step: `arc 20 90 4 10` has 0.64 stud on a track 10 wide, with 16 blocks 0.16. Neighbours overlap inside the turn; every second block is 0.02 stud lower, so that they do not flicker. One command is one edit.

A chicane that climbs, then a ramp twice around the point 0 0:

```
spawn Start 0 1 0 12 1 30
paint 4086374
material ice
arc 40 90 12
ahead 30 5
arc 30 -180 16 10 20
add Ramp 14 0.5 2 8 1 4
arc 14 720 48 30
```

### Holes, closed tracks and what follows them

`close` takes the shortest of four ways (arc, straight, arc) that does not cross the track with less than a body between the two. The climb is spread over the whole way. Without RADIUS it takes the one of the last arc, then others. When nothing works, the answer gives the exact distance left, and a line to put before, tried on a copy: `Put this line before: ahead 48`. On 400 random tracks of one to six pieces, 379 closed, 2 closed with the line given, 19 had no way found.

`rail`, `posts` and `pillars` follow the track from its first block to the selected one, or only its LAST blocks. WHERE is `both`, `left`, `right`, `middle`, or studs from the middle, right above 0. UP is the height over the track. Rails and posts lean as the track does; pillars stay upright, and none stands on the same track passing below. Holes stay holes. EVERY is rounded so that the spaces are equal all along, and two lines with the same EVERY stand at the same places: a lamp goes on its post.

What one line of `rail`, `posts`, `pillars`, `row`, `ring` or `hollow` made is selected together: `paint`, `material`, `clear`, `shadow`, `shape`, `move`, `scale`, `turn`, `angle`, `delete`, `row` and `ring` change all of it, and `undo` takes it back at once. `arc`, `ahead` and the others still go on from the track, not from its edge. `select`, `add` or a new piece of track ends this.

`hollow` keeps the number and the name of its block for the floor; the rest is `NAME_Wall` and `NAME_Roof`. `row` and `ring` refuse copies that would flicker in one another.

Three whole maps, in `examples/`. A test walks each one from end to end and looks for faces in the same place.

| Map | What it holds | Lines | Written block by block |
| --- | --- | --- | --- |
| `circuit.scene` | a closed circuit on pillars, a jump, edges, a line, lamps | 25 | 1,063 |
| `tower.scene` | a spiral stair with its rope, four houses, a colonnade, a round road with trees | 35 | 989 |
| `skyway.scene` | nine jumps, a covered bridge, a stair, a curve to the last island | 23 | 196 |

Ten more shapes are in `examples/shapes.scene`, each under its title, in three to nine lines: an obby, a fence, a tunnel that turns, a chicane, a bridge, a pile of crates, an arena, seats in a half circle, a street, a tower. The obby:

```
spawn Obby 0 1 0 8 1 8
gap 6 1
ahead 6
paint 255
gap 6 1
ahead 6
paint 16711680
again 4 6
```

Limits:

- `arc` keeps its old bytes, so two of its defects stay. With RADIUS under 1.5 times the width of the track, every second block has its top at the same height where they overlap on the inside. Two arcs against each other with the same step, without a straight piece between, share a side plane at their joint. `close` and `join` avoid both.
- A track written out block by block has forgotten its way: `rail` then follows its last block only.
- `close` does not see blocks of other tracks, nor buildings.
- `again` repeats only pieces of track and their paint.
- A wrong line changes nothing and answers the form of its word, its limits and a line that works; an unknown word, the nearest one.

A whole quarter about Y written with `angle` is kept as `turn`, so both give the same bytes. Maps without the new words keep theirs.

Names do not set the class. For example, `add Seat 0 1 0 2 2 2` creates an ordinary Part. IDs are limited to 8,192 in command scripts, including deleted slots.

Invalid commands exit with code 2, a line number and a right line on standard error. Coordinates and sizes must remain finite. Dimensions must stay positive. Selection alone and unchanged transforms do not create an edit.

## Scope

The in-memory API lives in `model.blood`. Use `Scene.new()`, `add`, `part`, `select`, `selected`, `translate`, `scale`, `delete`, `undo`, `redo` and `rbxlx`. Object names may include spaces through the API. Each change records the affected part before and after the edit. Deleted IDs keep a vacant slot, so memory usage grows with additions and history.

This is an independent implementation of a small subset of Rustudio behavior. It creates fresh scenes and exports XML. The [strict importer](../import_scene/README.md) can reopen the supported subset of these files. Reopening starts with empty history and no selection. Select a saved ID before applying a transform. The SVG preview sorts on the far corner of each block, so intersecting parts can occlude each other incorrectly. The [desktop editor](../../docs/DESKTOP.md) adds an interactive perspective viewport, quarter turns about Y, RGB colours, a static-block character controller and a separate Luau process. The CLI keeps the smaller script vocabulary above. General place editing, nested objects and binary writing are still pending. The XML checks verify geometry and names. The Rustudio integration check verifies class counts. It does not execute a playtest.

`Part.top_at(x, z)` says how high a part goes above a place, whatever its angle and shape, and nothing when it is not there; `OrientedBox.top_at` takes the shape apart, `top_of` takes plain numbers. Use them instead of writing that again. A program that cannot depend on `scene` builds in `SOLID_TEXT`, the same text; a test compares the two.

`cases.blood` holds ten tilted, round and curved parts with their centre, axes and box, computed outside this package: a reader of angles compares itself with `scene.cases()`.

GPL-3.0-only.
