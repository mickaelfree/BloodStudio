# BloodStudio desktop

This experimental Linux build pairs a Blood engine with a Python GTK 4 interface. It runs locally. No account or running server is required for basic editing.

## Open the application

For a prepared Linux x86-64 bundle, extract the whole folder to a permanent location and double-click **BloodStudio.desktop**. If the file manager prompts you, allow launching the trusted file. If your archive manager removed execution permissions, enable execution for the shortcut and build/bloodstudio in file properties. The **Ajouter au menu des applications** button adds an entry under the current user's application directory. Keep the folder where you installed it. Removing that menu entry leaves projects untouched.

A source checkout needs a one-time build with `make desktop` and the [pinned compiler](../README.md). Install Python 3.10+, PyGObject, pycairo, GTK 4.10+, GtkSourceView 5 and a symbolic icon theme. The tested Arch packages are python, python-gobject, python-cairo, gtk4, gtksourceview5 and adwaita-icon-theme. A checkout without the engine cannot run the editor.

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

Run `make desktop` and the test suite. Invoke `python3 tools/package_linux.py /path/to/blood-0.0.26` with the directory containing the pinned compiler's notices. The archive uses tracked source files and the two prepared files in build. Keep the public benchmark in build/Comparatif.html and check the archive for local data before sharing it. Public downloads are snapshots. Later source changes require a fresh package.
