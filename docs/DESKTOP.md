# BloodStudio desktop

Extract [the Linux x86-64 download](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip) and double-click **BloodStudio.desktop**. If your file manager prompts you, allow launching the trusted file. You can also double-click **build/BloodStudio** directly. Keep the folder together. If your archive manager removed execution permissions, re-enable execution for the launcher, **build/BloodStudio** and **build/bloodstudio-luau**.

To find BloodStudio in your Linux app launcher, put the extracted folder in its permanent location first. In the editor, choose **File → Add to App Launcher…**, check the paths and click **Add Shortcut**. The shortcut points to the current executable. Existing entries are left untouched.

The current Linux x86-64 editor requires GTK 4.12+, GtkSourceView 5, Adwaita icons, libcurl 7.85+, Jansson 2.10+, libsoup-3.0 ≥ 3.2, glibc 2.38+ and libstdc++ with GLIBCXX_3.4.29. The executable dynamically links these libraries even for offline editing. Install the system CA certificate bundle for sign-in and Open Cloud. The shortcut in the ZIP uses /usr/bin/python3 to locate and run the executable. Offline scene editing needs no Python, Rustudio, Rojo, web browser or account. We tested on Arch Linux with a headless Wayland test display. Hardware desktops, Windows and macOS still need separate validation.

[Watch the editor](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/editor.mp4) · [Recording method](../film/desktop) · [Français](DEMARRAGE.md)

![Native editor window](media/editor.png)

## Try Sky Islands

The Linux source build adds [Blood Photo](PHOTO.md) in Plugins and a second shortcut, **BloodPhoto.desktop**. It accepts a clean scene capture or a local static PNG. Keep the executable **build/bloodstudio-photo** next to the editor.


| Goal | Action |
| --- | --- |
| Start a baseplate or open a supported export | File → New / Ctrl+N, File → Open from File / Ctrl+O |
| Navigate | Right-drag to turn, middle-drag to pan, scroll to zoom, F to focus a selection |
| Edit a block | Select in the viewport or search Explorer, choose Move or Scale, drag in X/Z or hold Shift to change Y. Check the snap setting in the status bar. |
| Enter exact values | Change the name, position or world dimensions in Properties. Press Enter to apply. Swatches apply immediately. |
| Modify the scene | Part adds a block above the selection. Ctrl+D duplicates, Ctrl+R rotates by 90° around Y, Delete removes the selection. |
| Undo and redo | Use Edit → Undo / Redo or Ctrl+Z and Ctrl+Y with the viewport focused. The script buffer has its own text history. |
| Run a test | Choose Home → Script and change the colour values. Press F5 or Play. Move with WASD, ZQSD or arrows and jump with Space. Pause, resume with Play and stop with Escape. |
| Save | File → Save to File As. Choose a **new** filename ending in .rbxlx on a filesystem that supports hard links. Existing files are never replaced. |

### Player starts, seats and R15 guides (source branch)

**Avatar → Settings** and **Accessory** open the same fitting panel. It uses public profile and catalog metadata only when requested. A failed request retains the previous choices. The preview uses local body colors and simple accessory proxies. It does not import catalog textures, purchase items or update a Roblox account. Including IDs in a guide requires explicit consent and an empty Main. The tests use mock HTTP responses and an offline Luau environment. Real account rendering remains unverified.

**F7** starts two local figures on one keyboard. Player one uses WASD or ZQSD and Space. Player two uses arrows and Enter. Shift+F5 stops the run. There is no replication between clients.


1. Choose **File → New**, select Baseplate, then **Home → Character → Départ du joueur**. This inserts a neutral SpawnLocation on top of the selection. Rename it in Properties. Searching Explorer for its class still finds it.
2. Select Baseplate again, choose **Window → Insert Object → Seat** and move the seat clear of the pad, for example to X = 6, Y = 0.5, Z = 0. Both object types support the usual copy, paste, undo and transform commands.
3. **Avatar → Character → PNJ R15** inserts the [guide script](../studio/native/character.luau) into an empty Main as one undoable text edit. It refuses to overwrite an existing draft. Review the code and save a new RBXLX copy.
4. Open that copy in **Roblox Studio → Test (F5)**. Roblox supplies the player character, seat behavior and the server API that creates the guide. The guide is an anchored NPC created on startup. It is separate from signed-in players. Check Output if creation fails. Keep the original file for future editing in BloodStudio.

In offline Play, the first usable SpawnLocation wins. Without one, the controller falls back to the first valid block. The jointed figure is drawn from fifteen local boxes and does not enter the saved file. The shim exposes the supported classes and read-only flags. It cannot run Roblox avatar services, dress an account avatar, simulate a seated Humanoid or host players. The guide script prints a notice and exits there.

### Check a generated R15 guide with two Roblox Studio clients

This [server-side test](../tests/studio/validate_r15.server.luau) is a source candidate for a local Roblox Studio session. It has not been run on the Roblox engine. It does not run as part of the BloodStudio importer, Play command, game template or publish dialog.

1. Open a disposable, trusted copy with one enabled neutral SpawnLocation, one enabled Seat and one generated R15 guide. Leave the main server script alone. Add a separate temporary Script under ServerScriptService and paste the test source there.
2. Set `expectedGuides` to the number of top-level R15 NPCs the test scene creates. The optional `expectedAccessory` accepts a numeric asset ID for a private run. Keep these changes local.
3. Choose [Server & Clients](https://create.roblox.com/docs/studio/testing-modes) with two clients. Read **server** Output. Within 45 seconds the check expects two separate live characters with matching owners, the two enabled objects and the configured number of non-player R15 rigs. The optional check compares the asset ID in the applied description. It retries failed description reads until the deadline and distinguishes an unavailable description from a missing accessory. It cannot verify the rendered mesh or texture.
4. After the first pass message, have one player sit, stand and leave the seat empty for a second. Have the other player sit on that same seat. Look for the separate handoff message within 90 seconds. Keep the same two players and the original enabled seat throughout. A roster change, a removed or disabled seat, or a timeout is inconclusive. The script observes the seat and does not teleport or control either player.
5. Stop the test and close the copy without saving. The test only reads server state. Check both client views separately for replication, animations and visual fidelity. This exercise cannot validate BloodStudio's native networking.

### Ribbon and shortcuts

Home, Model, Avatar, UI, Script and Plugins follow the Rustudio tab order. Unavailable commands are grey. Plugins contains the [built-in modeling, translation and film tools](FUSION.md). The desktop does not load third-party plugins. The Creator Store, cloud inventory, avatar builder, UI authoring and most constraint tools are unavailable. Grey service names in Explorer are navigation placeholders. The editable data lives under Workspace and ServerScriptService.

- Use 1, 2 and 3 for Select, Move and Scale. Ctrl+4 selects Rotate. Drag horizontally by 60 pixels for each 90° turn. Escape cancels a drag. Ctrl+R turns the selection once. The movement checkbox toggles one-stud steps. Rotation is limited to quarter turns.
- Cut, copy and paste a selected Part with Ctrl+X, Ctrl+C and Ctrl+V. The clipboard stays inside the running editor. It survives New and Open. Paste places the copy above the selection or the copied Part. Edit → Paste at Original Location preserves the original coordinates.
- Ctrl+F searches Explorer or the open script. Ctrl+G jumps to a script line. Use Ctrl+Shift+P to filter Properties. Double-check unapplied values before changing the selection. The script buffer uses standard text shortcuts.
- Alt+X toggles Explorer, Alt+G toggles the grid and F11 toggles fullscreen. Drag panel dividers to resize. Reopen closed panels from Window or choose Window → Reset Layout.
- F5 starts or resumes Play. Shift+F5 or Escape stops it. The scene and script cannot be published during Play.

## Write an existing Roblox game in Blood

Open the `studio.game` file of a [received game](ROBLOX.md). The **Script** menu and tab then work on its `src/` folder:

- **Convertir tout le jeu en Blood** or **en Luau**, or only the open or selected script (Ctrl+Shift+B, Ctrl+Shift+L). `studio convert` runs in the background. While it rewrites the files, the window refuses saves, edits and uploads. Scripts that cannot be converted keep their text and appear in a list with the reason and the line.
- **Rechercher dans tous les scripts** (Ctrl+Shift+F) reads Blood and Luau files, ignores ASCII case and stops at 300 lines. A result opens the file at its line.
- Explorer writes Blood or Luau after the class of each script. The file is found from the instance of `base/`, so a script renamed or moved in the window keeps its file. A script from `code/` has no file in `src/` and is changed there.
- A Blood file is saved only when the game builds. Otherwise the previous file comes back, the typed text stays, and the line named by the converter is underlined.

Greyed commands give their reason in a tooltip. `make smoke-editor` drives all of this on invented games with `tests/studio_roblox_editor.sh`. Add a folder to that script to keep the pictures.

## Sign in with Roblox on Linux

![The account menu before signing in](media/account.png)

This optional feature displays your Roblox profile. It grants **no publishing permissions**. [File → Publish](#send-a-version-to-an-existing-roblox-place) still requires a separate Open Cloud key and confirmation. Sign-in has [offline test coverage](#offline-sign-in-tests) only. A real account has yet to be verified.

1. Click **Sign in** at the right of the ribbon or choose **File → Account**. For first-time setup, choose **Configure…** and **[Open Creator Dashboard](https://create.roblox.com/dashboard/credentials?activeTab=OAuthTab)**.
2. [Register your OAuth app](https://create.roblox.com/docs/cloud/auth/oauth2-registration) for local testing as a public client using PKCE. Enable only `openid` and `profile`. Set the redirect URL to exactly `http://localhost:53682/oauth/callback`. Roblox allows this localhost URL for local debugging.
3. Enter only the app’s **numeric public Client ID** in BloodStudio. Keep the client secret, API keys and password out of this field. Select **Save & sign in**.
4. Choose your account and review the requested permissions on Roblox in the browser on the same computer. Return to **File → Account** to check your display name, `@username` and user ID.

After setup, choose **Sign in → Sign in with your browser**. Each attempt starts a local listener for up to three minutes. The browser returns a single authorization code bound to the request with state and PKCE S256. **Cancel** closes the listener and discards late results. The editor uses the token once to read UserInfo and discards it.

BloodStudio keeps the profile in memory for up to 15 minutes. **Sign out** clears it locally and leaves your browser session active. The only sign-in setting saved to disk is the public client ID in `$XDG_CONFIG_HOME/BloodStudio/roblox-client-id` (normally `~/.config/BloodStudio/roblox-client-id`).

## Prepare an agent copy inside the desktop

Click **MCP** and select a local Rojo `.project.json` or Jump Lab. Enter a new ID, then **Create isolated copy**. This creates a sibling folder and records it in the local project registry. The original source scripts stay unchanged. **Copy MCP JSON** gives your client an stdio configuration restricted to that ID. Do not share it publicly because it contains local paths. The UI launches no model and does not change any client settings.

Use **Build copy (.rbxl)** with Node.js 24+ and Rojo 7 on PATH. **Inspect build** opens the generated file in the read-only inspector. Reopen the result after rebuilding because an existing inspector holds a snapshot. This workflow operates on the chosen Rojo project independently of the current XML scene. The MCP server cannot publish. [Agent examples](AGENTS.md)

## Inspect binary places and models

**File → Open from File** accepts a regular local file of up to 8 MiB. In this source candidate a supported `.rbxl` or `.rbxm` uses the main viewport with a **read-only** Explorer on the right. Search by name, class or identifier. Pages contain up to 100 rows. The list indents nested objects and Properties shows the parent identifier. The Blood decoder checks instance counts, parent links and cycles. It accepts up to 65,536 instances and 4,096 classes and falls back to the class name when the Name column is absent. Large decoded chunks, invalid names and unsupported encodings can prevent inspection.

In the source candidate, select a row or click a projected box to inspect it. Use the arrow keys on a row to navigate, collapse or expand. Searching includes collapsed descendants. With the viewport or a row focused, press **F** or click **Focus** in Properties to frame the selected boxes and their descendants. Right-drag to orbit the new center. The wheel moves toward or away from the focused selection. Middle-drag at any distance to pan and switch to free navigation. Right-drag then turns in place and the wheel travels along the pointer ray. Hold Shift for fine steps. The editable viewport starts in free navigation and supports the same gestures. With the canvas focused, Ctrl+plus and Ctrl+minus zoom along the center line and Ctrl+0 resets the view. **Reset view** restores the starting camera of the active preset and clears pan and zoom. If a large horizontal slab dominates the scene, **Fit all** shows the entire place and **Fit content** frames the other objects. Both views keep the slab visible and selectable. Scripts open as read-only text. The preview uses Size and CFrame under Workspace or across model roots when Workspace is absent. It omits missing or invalid transforms and terrain. Meshes and unions appear as bounding boxes. Above 4,096 boxes the view draws the whole place, up to 60,000 boxes, and starts near its SpawnLocation.

Select a Model, Actor or Tool to inspect its computed world pivot. For a recognized primary part, **Go to PrimaryPart** reveals the referenced instance and clears a filter that hides it. **Go to parent** follows the actual hierarchy one level up. The part's local **PivotOffset** contributes to the model pivot. A direct attachment on the part still follows its CFrame.

In the source candidate, select a binary **RopeConstraint** with stored attachment references. **A0** and **A1** reveal their targets even across folded branches and filters. **Frame ends** fits the available world points without changing selection. A single projected endpoint gets a dot. Two get a straight diagnostic line. Missing positions do not prevent navigation to valid instances. **F** keeps its existing behavior. This read-only overlay does not run physics or scripts.

In this source candidate, select an **Attachment** or **Bone** in Explorer. Properties shows its local CFrame, the computed world frame when available, and any stored Bone.Transform. The orange origin and red, green and blue axes indicate local X, Y and Z in the scene. Press **F** to center the point or frame a range. Only explicitly selected attachments contribute points. The overlay does not intercept clicks. A missing world frame leaves the local data available for inspection.

The binary inspector never runs scripts or imports those instances into the main scene. Shift-click or use Shift with Up or Down to select a range of visible rows. Properties follow the moving end. Supported Color3uint8 columns supply box colors. Hover over the filename or **Save exact copy…** for a count of decoded and opaque PROP columns, other chunks outside INST/PRNT/PROP/END, and bytes after END. **Save exact copy…** writes the original bytes to an unused local path with the same extension. The Linux writer compares the staged bytes and length with the original snapshot before linking the new file. A mismatch cancels the copy. **Close binary**, Escape or Ctrl+W restores the previous document. File → Publish and Play are unavailable until then. There is no binary editing or reserialization. A separate **Publish .rbxl…** action offers the exact file bytes captured at open. It requires a lowercase .rbxl suffix, a single root Workspace, a valid hierarchy, an uncompressed closing tag and no trailing data. Models (.rbxm) have no upload action. This structural check cannot verify scripts or opaque properties.

## File and runtime boundaries

The native document accepts [canonical BloodStudio exports](../studio/import_scene/README.md) with a single Workspace containing up to 8,192 anchored block IDs and optionally one ServerScriptService.Main. Maximum file size is 8 MiB. The loader rejects unknown data, including alternate XML formatting. The application opens a copy in memory. It checks that an export reopens exactly before publishing a new file. The editor cannot yet rewrite arbitrary .rbxl or .rbxlx games.

Opening a file does not run code. Only press Play on trusted scripts. The separate Luau worker evaluates Main once on a temporary scene. The supplied API implements Workspace lookup, GetChildren, FindFirstChild, Part position, size, colour, basic Vector3 and Color3 operations, print and warn. Only validated numeric updates reach the Play world. A script error rejects the batch. Stopping restores the edit scene, camera and history. If the Luau executable is missing the editor explicitly reports a physics-only session.

The helper has a 2 MiB limit including the generated scene, a 48 MiB VM heap, a 192 MiB address space, one second of soft CPU budget, a three-second alarm and up to 2,048 writes. Evaluation is synchronous and can briefly block the interface. This is a reduced offline runtime. It lacks general services, events, threads scheduled by the engine, networking and dynamic rigid bodies. The 240 Hz collision controller uses a box around the avatar. Closely intersecting blocks can render in the wrong order. The grid in Sky Islands is a visual reference. The character falls through it.

## Send a version to an existing Roblox Place

**This transfers the entire selected document, including its scripts.** Objects absent from the export will be absent from the new version. Back up the target first and use a separate test Place. The editor cannot merge a production game or verify the owner or Place name. Roblox checks the permissions of your key. This action only updates an existing Place.

1. Find the **Place ID** on the Creator Dashboard. In an experience configuration URL ending in `/places/1234/configure`, the target is `1234`. The experience or universe ID is a different number.
2. Follow the [Roblox place publishing guide](https://create.roblox.com/docs/cloud/guides/usage-place-publishing). Limit a user-owned Open Cloud API key to the intended experience. A draft requires `universe-places:write`. A live update requires `universe:publish`. Grant only what the operation needs.
3. In Edit mode, use **File → Publish** or **Alt+P**. The Save to Roblox and Publish variants open the same dialog. The editor checks that the current RBXLX snapshot reopens before proceeding. To send a binary file instead, open its inspector and click **Publish .rbxl…** there. Verify the source filename before proceeding. Enter the Place ID and the key in the masked field. The default creates an **unpublished version on Roblox**. To update the live version, explicitly select the option for players.
4. Review the ID, document size and replacement warning. Retype the same Place ID and confirm the chosen operation. Cancel before this final click to send nothing. The editor clears the input field at review and keeps the key in memory for this transfer and its status checks. It does not save it to a file, log it or put it in a command line.
5. Check the reported revision on the Creator Dashboard. An interruption, timeout or unexpected response can leave the result unknown. **Check the destination before trying again.** Stopping the local request cannot undo a transfer Roblox already accepted.

The [Linux adapter](../studio/native/publish.c) uses a background task and libcurl. It sends one HTTPS multipart PATCH to `apis.roblox.com/assets/v1/assets/{placeId}` with an `x-api-key` header, Place metadata, an explicit `published` flag and either an `application/xml` RBXLX payload or an `application/octet-stream` RBXL snapshot. TLS certificate and hostname verification are on. Automatic redirects and proxies are off. It checks the returned operation on the same host with at most 15 GET requests, two seconds apart. A confirmed result requires a matching operation path, completion, matching asset path, positive numeric revision and matching publication state. Uploads are never automatically repeated. The integration has **offline test coverage only**. No live upload has been verified.

## Build and verify

Use the [pinned compiler](../README.md), Clang 22, Python 3, pkg-config and development headers for GTK 4.10+, libpng, zlib, Pango/Cairo, GtkSourceView 5, libcurl 7.85+, Jansson 2.10+ and libsoup-3.0 ≥ 3.2. The generated Tabler icon header and [MIT notice](../studio/native/LICENSE-Tabler) are included. Regeneration alone requires fontTools. The visual comparison needs Pillow. The helper also needs g++ with C++17 and the specified MIT sources. The archive contains the exact required sources in build/luau-source.zip. Extract it to build/ to obtain build/luau0-src. In a source checkout, set LUAU_SRC to the pinned Rustudio vendor/luau0-src directory instead.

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

### Offline sign-in tests

Leave local port 53682 free. These tests check the PKCE authorization request, send synthetic callbacks to the loopback listener and simulate Roblox token and profile responses. They require no real Roblox credentials.

```sh
BLOODSTUDIO_TEST_DISPLAY="$PWD/build/test-display" python3 -m unittest discover -s tests -p 'test_account_*.py' -v
```

### Offline publication tests

The test executable wraps `curl_easy_perform` at link time. It uses synthetic data and fake replies without connecting to Roblox. Tests cover invalid IDs and keys, draft and live metadata, operation polling, cancellation, redirects, malformed responses, revision checks and rate limits. The GTK tests check binary payloads byte for byte, cancel both modes after a mismatched ID and confirm a simulated timeout after a double-click results in exactly one upload attempt. Without a display runner the GTK test is skipped.

```sh
BLOODSTUDIO_TEST_DISPLAY="$PWD/build/test-display" python3 tests/test_publish.py -v
```

For binary parity, use the [four pinned Rojo fixtures](../studio/inspect/README.md) with system liblz4. The optional Rustudio check compares three nested folder paths in an isolated session.

```sh
python3 studio/inspect/check_hierarchy.py /path/to/fixtures --rustudio "$(command -v rustudio)"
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

Build both executables and the CLI, then run the checks above. Invoke `python3 tools/package_linux.py /path/to/blood-0.0.29` with the directory containing the pinned compiler's notices. The archive uses tracked source files and the prepared binaries, Luau source archive and dashboard in build. The packager needs binutils (readelf) to check dynamic library dependencies and checks that binary inspection, publishing sources and the Tabler notice are tracked. Install the runtime libraries separately. Keep the public benchmark in build/Comparatif.html and check the archive for local data before sharing it. Public downloads are snapshots. Later source changes require a fresh package.
