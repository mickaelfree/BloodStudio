# BloodStudio desktop

Extract [the Linux x86-64 download](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip) and double-click **BloodStudio.desktop**. If your file manager prompts you, allow launching the trusted file. You can also double-click **build/BloodStudio** directly. Keep the folder together. If your archive manager removed execution permissions, re-enable execution for the launcher, **build/BloodStudio** and **build/bloodstudio-luau**.

The packaged version targets a recent Linux x86-64 desktop with GTK 4.12+, GtkSourceView 5, Adwaita icons, glibc 2.38+ and libstdc++ with GLIBCXX_3.4.29. The relative shortcut uses /usr/bin/python3 to locate and replace itself with the executable. The native application itself does not need Python, Rustudio, Rojo, a web browser or a server. We tested on Arch Linux with a headless Wayland test display. Hardware desktops, Windows and macOS still need separate validation.

[Watch the editor](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/editor.mp4) · [Recording method](../film/desktop) · [Français](DEMARRAGE.md)

![Native editor window](media/editor.png)

## Try Sky Islands

| Goal | Action |
| --- | --- |
| Start a baseplate or open a supported export | Nouveau / Ctrl+N, Ouvrir / Ctrl+O |
| Navigate | Right-drag to orbit, middle-drag to pan, scroll to zoom, F to focus a selection |
| Edit a block | Select in the viewport or search Explorateur, choose Déplacer or Taille, drag in X/Z or hold Shift to change Y. The snap step is 0.25 studs. |
| Enter exact values | Change the name, position or world dimensions in Propriétés. Click Appliquer les propriétés or press Enter. Swatches apply immediately. |
| Modify the scene | Bloc adds a Part above the selection. Ctrl+D duplicates, Ctrl+R rotates by 90° around Y, Delete removes the selection. |
| Undo and redo | Use the top arrows or Ctrl+Z and Ctrl+Y with the viewport focused. The script buffer has its own text history. |
| Run a test | Open Main.luau and change the colour values. Press F5 or Jouer. Move with WASD, ZQSD or arrows and jump with Space. Pause, resume with Jouer and stop with Escape. |
| Save | Ctrl+S or Enregistrer une copie. Choose a **new** filename ending in .rbxlx on a filesystem that supports hard links. Existing files are never replaced. |

## File and runtime boundaries

The native document accepts [canonical BloodStudio exports](../studio/import_scene/README.md) with a single Workspace containing up to 8,192 anchored block IDs and optionally one ServerScriptService.Main. Maximum file size is 8 MiB. The loader rejects unknown data, including alternate XML formatting. The application opens a copy in memory. It checks that an export reopens exactly before publishing a new file. The editor cannot yet rewrite arbitrary .rbxl or .rbxlx games.

Opening a file does not run code. Only press Play on trusted scripts. The separate Luau worker evaluates Main once on a temporary scene. The supplied API implements Workspace lookup, GetChildren, FindFirstChild, Part position, size, colour, basic Vector3 and Color3 operations, print and warn. Only validated numeric updates reach the Play world. A script error rejects the batch. Stopping restores the edit scene, camera and history. If the Luau executable is missing the editor explicitly reports a physics-only session.

The helper has a 2 MiB limit including the generated scene, a 48 MiB VM heap, a 192 MiB address space, one second of soft CPU budget, a three-second alarm and up to 2,048 writes. Evaluation is synchronous and can briefly block the interface. This is a reduced offline runtime. It lacks general services, events, threads scheduled by the engine, networking and dynamic rigid bodies. The 240 Hz collision controller uses a box around the avatar. Closely intersecting blocks can render in the wrong order. The grid in Sky Islands is a visual reference. The character falls through it.

## Build and verify

Use the [pinned compiler](../README.md), Clang 22, Python 3, pkg-config, GTK 4.10+ and GtkSourceView 5 development headers. The helper also needs g++ with C++17 and the specified MIT sources. The archive contains the exact required sources in build/luau-source.zip. Extract it to build/ to obtain build/luau0-src. In a source checkout, set LUAU_SRC to the pinned Rustudio vendor/luau0-src directory instead.

```sh
make desktop
make luau LUAU_SRC=build/luau0-src
make test
python3 tools/check_desktop.py --rustudio "$(command -v rustudio)"
```

For a headless Linux test use the bundled single-client Wayland test utility. It has no physical keyboard or mouse. The exercise drives GTK controls, passes selected file paths, feeds pointer deltas and injects movement keys into the timer. It checks the rendered window and saves three screenshots in a new private subdirectory when --keep is specified. The Rustudio option enables isolated import, script extraction and a Play comparison using the synthetic test case.

```sh
cc -std=c17 -O2 tests/wayland_test.c -o build/test-display
python3 tools/check_desktop.py --display-wrapper build/test-display --keep build --rustudio "$(command -v rustudio)"
python3 tools/measure_native.py --display-wrapper build/test-display --runs 3
```

## Separate Rojo and inspection tools

**BloodStudio-Tools.desktop** launches the previous Python GTK utilities. They require Python 3.10+, PyGObject, pycairo, GTK 4.10+, GtkSourceView 5 and a symbolic icon theme. The following workflows belong to those utilities.

## Visual editing

- **Éditeur de scènes** opens a sample bridge. Select an object in the viewport or explorer. Drag it on the ground plane, hold Shift for height or enter coordinates and dimensions. Use undo and redo for changes.
- Save a new .scene file to keep the edit log. Export a separate .rbxlx to use in Rustudio. Choose a new filename for exports. Only the supported anchored block subset can be reopened for editing.
- General .rbxl and .rbxm files open for structural inspection. Unsupported XML is read-only when the scanner can parse it. **Vers Rustudio** hands a disposable copy to the external editor. Save valuable changes outside the cache.

## Editing Luau

Open **Autre projet Rojo** and choose a trusted local copy of a .project.json file. Use Ctrl+P to find a source and Ctrl+S to write it to the selected project. The editor follows in-project Lua and Luau references. It rejects symlinks and external paths. Lua highlighting is approximate for Luau.

**Construire la copie** (Ctrl+B) calls Rojo, validates the binary class table with Blood and produces build/BloodStudio.rbxl. This checks structure. It does not check script behavior. **Ouvrir dans Rustudio** opens that build. **Jouer** (F5) starts Rustudio Play and executes the game's scripts locally. The launcher expects Rojo and Rustudio on PATH or in the usual user tool directories. You can set ROJO_BIN, RUSTUDIO_BIN, BLOODSTUDIO_BIN and LUNE_BIN explicitly.

A project shortcut can supply --project, --place for a separate read-only reference, --report and --name to desktop/home.py. The optional --postprocess passes a trusted Lune script relative to that project to the build. Its two arguments are the raw and output place paths. It executes code with the user's permissions. This option never applies to other projects opened from that launcher. Rebuilding can replace the generated file. When the file was changed externally the editor asks before archiving and rebuilding. Keep source edits in the working project.

## Benchmarks

**Performances** opens the offline report in your browser. The [measurement protocol](PERFORMANCE.md) explains the different workloads and how to add Windows results. None of these buttons publishes a game.

## Package a tested build

Build both executables and the CLI, then run the checks above. Invoke `python3 tools/package_linux.py /path/to/blood-0.0.26` with the directory containing the pinned compiler's notices. The archive uses tracked source files and the prepared binaries, Luau source archive and dashboard in build. Keep the public benchmark in build/Comparatif.html and check the archive for local data before sharing it. Public downloads are snapshots. Later source changes require a fresh package.
