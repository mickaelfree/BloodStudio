# Scene editor in Blood

Build a new, flat Workspace from a text script. The editable objects are anchored, axis-aligned Part, SpawnLocation and Seat instances. The editor keeps a stable numeric ID for each addition, tracks the current selection and stores reversible edits. The command line emits Roblox XML to standard output only after the whole script succeeds.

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
| `delete` | Remove the selection and clear focus. |
| `undo` | Restore the previous edit and its prior selection. |
| `redo` | Reapply the undone edit. A new edit discards redo history. |

Names do not set the class. For example, `add Seat 0 1 0 2 2 2` creates an ordinary Part. IDs are limited to 8,192 in command scripts, including deleted slots.

Invalid commands exit with code 2 and a line number on standard error. Coordinates and sizes must remain finite. Dimensions must stay positive. Selection alone and unchanged transforms do not create an edit.

## Scope

The in-memory API lives in `model.blood`. Use `Scene.new()`, `add`, `part`, `select`, `selected`, `translate`, `scale`, `delete`, `undo`, `redo` and `rbxlx`. Object names may include spaces through the API. Each change records the affected part before and after the edit. Deleted IDs keep a vacant slot, so memory usage grows with additions and history.

This is an independent implementation of a small subset of Rustudio behavior. It creates fresh scenes and exports XML. The [strict importer](../import_scene/README.md) can reopen the supported subset of these files. Reopening starts with empty history and no selection. Select a saved ID before applying a transform. The SVG preview sorts on the far corner of each block, so intersecting parts can occlude each other incorrectly. The [desktop editor](../../docs/DESKTOP.md) adds an interactive perspective viewport, quarter turns about Y, RGB colours, a static-block character controller and a separate Luau process. The CLI keeps the smaller script vocabulary above. General place editing, nested objects and binary writing are still pending. The XML checks verify geometry and names. The Rustudio integration check verifies class counts. It does not execute a playtest.

GPL-3.0-only.
