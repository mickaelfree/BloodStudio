# Porting ledger

The reference is [rustudio 0.11.5](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df). The [inventory](upstream-files.csv) records the package, path, byte count and Git blob ID of 925 Rust files outside the vendor directory, including tests and build scripts. Verify a local checkout with `python3 tools/verify_upstream.py /path/to/rustudio`. File counts do not measure user-facing completeness.

## Framing and orbit · source candidate based on ddbaabb · 30 December 2026

**F** in the editable viewport now fits the selected block without rebuilding Properties. Camera drag and reset also leave unapplied fields alone. The read-only binary viewport retains its own camera and up to 4,096 oriented boxes in Blood. Right drag reprojects them without parsing the file again. **F** includes selected rows and their descendants in the original document order, including folded children. The mask is separate from row highlighting. Scripts without renderable descendants leave the camera alone. No script execution, binary editing or new publication path is involved.

The reference is [selection bounds and focus](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/src/app.rs#L3759-L3802) and [Camera::frame](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-render/src/camera.rs#L519-L540). Manual perspective framing uses half the world bounding diagonal with a minimum radius of one stud. Automatic overview retains its aspect adjustment. Attachment positions, orthographic mode, mesh silhouettes and true 3D pan and dolly in the binary view remain outstanding.

- On synthetic data, the C selection mask matched a separate subtree walk on all 54,912 combinations of seven rows, including disjoint selections. The helper also handled a depth of 100,000, above the importer limit. Drag offsets passed 128 delivery intervals. Both tests ran with C17 at -O2 and again under UBSan. The window adapter was checked separately with mock widgets and a mock queue.
- Run `python3 -B -m unittest discover -s tests -p 'test_binary*.py'`. Eleven tests passed here. The Blood, GTK and Cairo development checks were skipped. The Cairo test passed separately with the system runtime and local declarations. The global Python suite still needs the built CLI.
- Seven new Blood tests and the extended GTK traces need a configured build. Run `make test`, `make test-binary-preview`, `make test-desktop` and `make test-fusion` before integration. Check the editable Properties draft, Harbor focus and orbit, the Wide presets, reopening a binary and restoration of Main. Repeat the six visual comparisons. No executable Rust comparison, new performance data, installer or video is claimed for this candidate.

## Depth at the pointer · source candidate based on 1faed3f · 30 December 2026

The editable Blood camera and the read-only binary viewport now compare surfaces at the pointer. The [pinned Rustudio picker](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/src/viewport.rs#L824-L847) keeps the nearest eligible intersection. Our [implementation](../studio/inspect/README.md) interpolates reciprocal camera depth over projected box triangles. It skips locked binary parts but keeps invisible unlocked parts selectable. In both views the Cairo adapter corrects opaque occlusion for up to 256 faces. This bound limits pairwise work. Larger frames and translucent surfaces can still show incorrect overlap.

- Run `python3 -B -m unittest discover -s tests -p 'test_binary*.py' -v`. The C picker at -O2 matched an independent ray/box calculation on 40,672 queries across two scenes and another 1,271 on a third grid. A separate two-plane test checked both draw orders at 58,081 positions. The Cairo test compared picks and pixels on 12,840 samples. The editable clip also passed a 960 × 640 check. Cairo ran separately with local declarations and the Linux runtime under UBSan. All inputs were synthetic.
- The release Blood camera test targets the same third grid. The GTK exercise opens a generated Crossing.rbxl and clicks both panels before and after zooming and panning. These checks require the missing Blood and GTK toolchain. The existing CLI-dependent Python tests also require a build. No new Rustudio executable comparison, editor timing or screenshot measurement was possible here.
- Before integration, run the four make targets listed below, validate the wide floor and script restoration and repeat the six visual comparisons. Next check selection focus, orbit, mesh silhouettes and transparency ordering. Keep binary editing disabled and preserve the launcher until the desktop passes.

## Read-only binary transparency and selection candidate · 30 December 2026

Based on `18f017d`. The [Blood reader](../studio/inspect/README.md) associates Transparency and Locked with each instance before PRNT reorders the rows. The desktop uses these properties for compositing, Properties and selection. Locked pieces remain available in Explorer. A fully transparent, unlocked part is still a click target. Filtering the same script no longer resets its text buffer. Closing a binary inspection returns focus to the previous Main search field if it was active.

- Local checks on synthetic inputs covered six nodes, 24 rotations and 24 malformed files with the independent Python reader. Seven binary tests passed, including C picking, range selection and exact-copy failure cases. The GTK and Cairo tests were skipped by discovery. The Cairo test passed separately against the Linux runtime with local declarations, optimization and undefined behavior checks. A separate comparison of 32 opaque Cairo buffers against `18f017d` found no differences. This only checks the isolated painter.
- Before merging, run `make test` with the pinned Rustudio and Rojo fixtures, `make test-binary-preview`, `make test-desktop` and `make test-fusion` on a configured Linux desktop. The extended traces check locked and invisible selections, the wide floor, script filtering, draft recovery and undo. The current runner lacks Blood, Rustudio and GTK 4 development files. The full Python discovery also needs the built CLI. No new desktop benchmarks or screenshots were produced.
- Keep publication tests offline. The original binary snapshot is immutable and edits stay disabled. Recheck [visual parity](VISUAL.md) before updating the launcher or any download. Next compare depth selection on intersecting objects and focus and orbit behavior.

## Agent comparison in the Linux desktop · 30 December 2026

The [native Agents panel](AGENTS-DESKTOP.md) exposes six Blood mission briefs, local copy selection, bounded A/B source review, conflict flags and explicit build selection. Optional Blood drafts follow an allowlist. The comparison and workspace bridge still use Node, with GTK handling native widgets. Review never merges into the source project. No additional MCP tools were exposed.

The Linux run passed 117 Blood workspace tests, 19 native editor tests, 19 Sculta tests, 105 Python tests and 37 Node tests. The desktop and Fusion traces passed, including a real software MP4 render. The [six tab checks](VISUAL.md) retain the previous Home score. The Plugins ribbon differs because it includes the Agents button. The [concurrency notes](MULTI-INSTANCE.md) distinguish scripted clients from model inference. No Windows, macOS or official Roblox Studio session was available.

Next, preserve exact local snapshots during review, improve complex place import and script inspection, and retain read-only binary handling until edits preserve unknown properties. The installed launcher and existing release archives remain unchanged.

## Binary viewport on Linux · 30 December 2026

Validated the dock from `33d58e8` on Linux with Blood 0.0.26, GTK 4 and the synthetic Wayland display. The camera now frames the contents when an oversized, thin horizontal box would make them hard to see. It still draws and picks every eligible box. **Fit all** and **Fit content** switch between two projections of the same read-only snapshot. The fallback is the original view. The camera uses geometry alone and cannot distinguish a roof from an ocean. Intersecting surfaces can still have incorrect occlusion.

- The GTK test checks picking before and after toggling an oversized 2,048 × 1,024 floor, including zoom reset. All nine binary tests passed. The full run passed 116 Blood workspace tests, 18 native editor tests, 19 Sculta tests, 104 Python tests and 27 Node tests. Some suites overlap. The standard desktop trace, Fusion trace and all six [ribbon comparisons](VISUAL.md) ran again. The existing pixel scores on the 27-Part control scene are unchanged.
- The [Linux measurements](MULTI-INSTANCE.md) distinguish two simultaneous editor processes, two scripted agent sessions and the separate rendering workload. The unchanged scene copy remains byte-preserving. Do not enable binary edits until changed documents round-trip with unknown properties and chunks intact.
- Next compare selection, orbit and focus with the pinned Rustudio sources. Test script restoration after inspecting a model, handle unsupported property types and improve overlapping-face visibility. Continue the [Fusion work](FUSION.md) independently. Official Roblox Studio and Windows/macOS parity remain unverified.

## Earlier binary dock source candidate · 30 December 2026

This candidate builds on the Linux checkpoint `26c1362` and retains the [Fusion tools](FUSION.md). Earlier validation results below apply to their original revisions. The installed launcher and release assets have not changed.

- The read-only binary document reuses the main drawing area and switches the right dock to Explorer and Properties. Closing it restores the prior document. Shift selection follows the visible preorder across pages. Blood reads planar Color3uint8 columns in INST order before resolving PRNT order. Cairo uses the resulting RGB and outlines each selected box. Missing colors use the preview default.
- **Save exact copy…** uses the immutable input snapshot. Tests cover unknown chunks and properties, name conflicts including links, interrupted writes and a full disk simulation. Byte equality for an unchanged snapshot says nothing about saving edits. Keep binary editing disabled until isolated edits can round-trip without losing unknown data.
- Offline checks ran on Linux. The Python reference accepted six typed nodes and rejected ten malformed inputs. The C selection test exercised 10,609 anchor and focus pairs. The Cairo pixel test ran separately against the system runtime with local declarations at -O2 and with undefined behavior checks. These are isolated correctness checks. No new editor timings or visual similarity measurements were collected.
- Before integration, rebuild with Blood 0.0.26 and GTK 4, run `make test-binary-preview`, `make test-desktop` and `make test-fusion` with the documented dependencies. Compare the typed fixture against pinned Rustudio, exercise the dock from both edit and script views with unsaved changes, verify copy cancellation, and repeat the [visual checks](VISUAL.md) including Home and Model. Keep all publication tests offline. The dock has yet to run on a graphical host.

## Integrated desktop tools · 30 December 2026

The [source build](FUSION.md) extends `ef81837`. Its GTK test inserts a Sculta quay, undoes and redoes the insertion, checks script preservation, translates Blood to Luau, reopens a fresh RBXLX copy, runs the script and exports a Bloodshot film. The optional render test requires a working local renderer. Stable downloads and the installed launcher are unchanged.

- The Blood geometry processor implements a subset of Sculta. The block adapter uses Python. Curves lose detail in the editable representation.
- Two integer functions produced 30,258 identical results in optimized Blood and generated Luau. The [naval example](../examples/naval.blood) added 27,872 matching results across three related functions. The editor and Rustudio 0.11.3 both reported 175 hull points after reopening a 36-Part scene. The translator accepts one to eight functions per source. Expand coverage with differential tests for each new construct. Keep unsupported programs and manually edited generated blocks intact.
- The next desktop milestone is the shared Explorer and viewport for binary documents. Maintain the read-only boundary, then verify preservation of unknown bytes and compare input traces against the pinned application. Test the new tools alongside each change. Full desktop parity, equivalent end-to-end comparisons with Rustudio and Roblox Studio, and Windows and macOS validation remain open.

## Earlier separate binary inspector · 30 December 2026

This source branch starts from `d37b6e1`. The installed launcher and released binaries are unchanged. Blood now passes the hierarchy, script text, typed properties and projected faces to a separate read-only inspector. Its view shows oriented boxes with fixed camera direction, pan and zoom. Picking and Explorer selection share the original preorder row index. Source is displayed as plain text and never evaluated. No binary serializer is enabled.

The [Rustudio Explorer](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/src/explorer.rs#L1099-L1156) is the reference for arrow navigation. This implementation keeps PRNT sibling order, supports one selection and displays scripts inline. Sorted children, range selection, script tabs and Orbit remain open.

- Checked offline with synthetic data. The Python reference verifies corner coordinates, tree order, flags and script content. Optimized C tests exercise selection across 1,306 widths, a 65,536-node chain and actual Cairo image pixels, including clipping and selection outlines. These are isolated correctness checks.
- Verified on Linux with Blood 0.0.26 and GTK 4. All five binary preview tests, including the synthetic Wayland interaction, passed. See [visual comparison](VISUAL.md) for all six ribbon tabs. Binary editing remains disabled.
- Next integrate this hierarchy with the main viewport, then prove byte preservation of unknown properties on isolated copies before enabling binary editing. Keep the original snapshot and the editable scene separate. Test publication offline only.

## Desktop checkpoint · 30 December 2026

| Area | Evidence | Remaining work |
| --- | --- | --- |
| Simulation clock and grass packing | Ported kernels and Rust reference drivers match the supplied vectors and long workloads. | Wire both into simulation and terrain rendering. |
| Scene history | Stable IDs, picking, drag, inspector edits, quarter turns, colours, duplication, deletion and undo/redo on a flat Workspace. | Hierarchies, general transforms, grouping and multi-selection. |
| Scene export and reopen | Rustudio reads the block exports and optional Main script. The importer requires exact reserialization and rejects unsupported constructs. | General lossless XML read, write and preservation of unknown data. |
| Binary reader | Framing verified on 1,180 chunks. Class metadata verified on 104 type entries across four files. All 111 nodes recovered with referents, names and parents. Synthetic tests now cover script source, sizes, flags, CFrames and 24 rotations on Rustudio exports. | Still missing lossless typed property round trips, shared strings and binary editing. |
| Desktop | Blood main loop with GTK 4 and Cairo bindings. Perspective camera, orbit, pan, zoom, clipping, picking and Explorer. | Hardware renderer, meshes, materials, lighting, terrain, docking and animation. |
| Play | Blood controller for static blocks, steps, jumping and respawn. Isolated C++ Luau helper runs one startup script and sends validated property writes. | Services, events, scheduling, complete instance model, constraints, character rig and general physics. |

The [Linux application](DESKTOP.md) opens Sky Islands from BloodStudio.desktop. The native implementation lives in [studio/native](../studio/native), [scene](../studio/scene) and [import_scene](../studio/import_scene). The screen layout follows the reference’s src/studio_ribbon.rs, src/explorer.rs, src/properties.rs, src/script_editor.rs and src/viewport.rs. The sample scene is original. The menus, palette and Tabler glyphs are attributed in [NOTICE](../NOTICE.md). Keep BloodStudio-Tools.desktop and the Agents kit available as separate tools.

The 38-step GTK test includes rotations, script editing, save, reopen, Play, pause, Stop, an overwrite refusal, drag undo and rejection of an invalid script transform. It also checks all six ribbon tabs, panel restoration, search, internal copy and paste, canceling two separate Open Cloud review dialogs and opening the account settings without changing an unsaved scene. A synthetic model cannot be uploaded. [Visual report](VISUAL.md). The installed Rustudio **0.11.3** imported the 27-Part fixture, reproduced all 253 script bytes and reported Y=7, local X/Z sizes 4/2, LookVector.X=−1 and RGB(240,86,91) in Play. These are narrow interoperability checks. The source reference is **0.11.5**. No full reference build or matched editor throughput was established. [Memory runs](../results/desktop-linux.json) and [method](PERFORMANCE.md) are separate from agent and kernel results.

The Linux **Sign in** button and **File → Account** open the same native popover. The OAuth flow uses the default browser, a loopback callback, PKCE S256 and UserInfo. The desktop tests use synthetic responses. A live test needs the operator’s registered public client ID and consent. The Linux app launcher command confirms a new shortcut and refuses to replace existing entries.

The Linux MCP button creates a scoped Rojo copy and a client configuration. The integration test sends real stdio messages to read, edit and rebuild the synthetic game. Attempts to switch workspaces and publish through MCP are rejected. Open Cloud upload is available from the desktop for editable XML or a complete inspected binary Place. Tests use a mock transport, never live credentials.

Next work should connect typed binary properties and hierarchical documents to the main Explorer and viewport. Preserve original bytes for unsupported data, require lossless round trips before enabling editing, and compare the selected Part, Script tab and Play controls against the pinned application. Home and Model have the largest ribbon errors. Most Avatar, UI, constraint, plugin and online commands remain unavailable. Re-run the full native trace before changing the default launcher or download. Preserve the isolated script test and never use a private game as a public fixture.

## Next milestones

1. Connect typed binary properties and the oriented box projection and picking routines to the main Explorer and 3D viewport in read-only mode. Verify script tabs and preserve unknown bytes. Keep writes disabled until general round trips are proven.
2. Unify the XML and binary document model. Preserve referents, class defaults, hierarchy, attributes and unknown properties through open, edit, undo, redo, save and reload. Add atomic output and fixture comparisons against Rustudio.
3. Build the desktop shell around the document. Connect Explorer, Properties, viewport selection, transforms, docking, script buffers, command routing, plugin boundaries, autosave and recovery. Verify fixed-camera captures and input traces.
4. Integrate Luau, engine services and physics. Use fixed-step traces for scheduling, contacts, controllers, animation, audio and replication. Separate known upstream gaps from regressions.
5. Connect accelerated rendering and player modes. Compare asset preparation, geometry, material, terrain, lights and UI against fixed scenes. Measure CPU and GPU frame distributions and peak memory on identical hardware.
6. Implement account, assets, network, Team Create, publishing, diagnostics and add-on support. Use synthetic offline test cases and established libraries for authentication and transport. Keep live account operations separate from automated tests.
7. Validate the reference's desktop, web and mobile targets individually. Record unsupported backend capabilities, packaging and platform-specific tests.

## Completion evidence

For each change, keep a source reference, a reproducible behavioral check, and failure cases. Keep Rust reference code isolated from the Blood runtime. Record platform gaps explicitly. Compare editor startup, load/save, editing latency, Play, frame times and memory only after the two builds perform the same work on the same scenes. Use fixed simulation steps for reproducible correctness traces and real time for interactive performance. Preserve all timing runs and record toolchain, hardware, scene checksums and settings. A port is complete only after the supported workflows, automated tests, platform builds and application-level comparisons are verified.
