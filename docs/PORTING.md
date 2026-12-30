# Porting ledger

The reference is [rustudio 0.11.5](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df). The [inventory](upstream-files.csv) records the package, path, byte count and Git blob ID of 925 Rust files outside the vendor directory, including tests and build scripts. Verify a local checkout with `python3 tools/verify_upstream.py /path/to/rustudio`. File counts do not measure user-facing completeness.

## Desktop checkpoint · 30 December 2026

| Area | Evidence | Remaining work |
| --- | --- | --- |
| Simulation clock and grass packing | Ported kernels and Rust reference drivers match the supplied vectors and long workloads. | Wire both into simulation and terrain rendering. |
| Scene history | Stable IDs, picking, drag, inspector edits, quarter turns, colours, duplication, deletion and undo/redo on a flat Workspace. | Hierarchies, general transforms, grouping and multi-selection. |
| Scene export and reopen | Rustudio reads the block exports and optional Main script. The importer requires exact reserialization and rejects unsupported constructs. | General lossless XML read, write and preservation of unknown data. |
| Binary reader | Framing verified on 1,180 chunks. Class metadata verified on 104 type entries across four files. | Decode referents, parent links, properties, shared strings and write binary files. |
| Desktop | Blood main loop with GTK 4 and Cairo bindings. Perspective camera, orbit, pan, zoom, clipping, picking and Explorer. | Hardware renderer, meshes, materials, lighting, terrain, docking and animation. |
| Play | Blood controller for static blocks, steps, jumping and respawn. Isolated C++ Luau helper runs one startup script and sends validated property writes. | Services, events, scheduling, complete instance model, constraints, character rig and general physics. |

The [Linux application](DESKTOP.md) opens Sky Islands from BloodStudio.desktop. The native implementation lives in [studio/native](../studio/native), [scene](../studio/scene) and [import_scene](../studio/import_scene). The screen layout follows the reference’s src/studio_ribbon.rs, src/explorer.rs, src/properties.rs, src/script_editor.rs and src/viewport.rs. The scene and UI are original. Keep BloodStudio-Tools.desktop and the Agents kit available as separate tools.

The 23-step GTK test includes rotations, script editing, save, reopen, Play, pause, Stop, an overwrite refusal, drag undo and rejection of an invalid script transform. The installed Rustudio **0.11.3** imported the 27-Part fixture, reproduced all 253 script bytes and reported Y=7, local X/Z sizes 4/2, LookVector.X=−1 and RGB(240,86,91) in Play. These are narrow interoperability checks. The source reference is **0.11.5**. No full reference build or matched editor throughput was established. [Memory runs](../results/desktop-linux.json) and [method](PERFORMANCE.md) are separate from agent and kernel results.

For the next desktop lot, wire hierarchical documents into this window. Start with the nested-folder binary fixture, attach Explorer to decoded referents and parents, and keep unsupported edits read-only. Re-run the full native trace before changing the default launcher or download. Preserve the isolated script test and never use a private game as a public fixture.

## Next milestones

1. Reconstruct the binary instance graph. Decode interleaved referent deltas and PRNT, check parent references and cycles, then compare the nested-folder fixtures with the reference reader. Add typed PROP support and preserve unknown data. Keep writes disabled for unsupported files.
2. Unify the XML and binary document model. Preserve referents, class defaults, hierarchy, attributes and unknown properties through open, edit, undo, redo, save and reload. Add atomic output and fixture comparisons against Rustudio.
3. Build the desktop shell around the document. Connect Explorer, Properties, viewport selection, transforms, docking, script buffers, command routing, plugin boundaries, autosave and recovery. Verify fixed-camera captures and input traces.
4. Integrate Luau, engine services and physics. Use fixed-step traces for scheduling, contacts, controllers, animation, audio and replication. Separate known upstream gaps from regressions.
5. Connect accelerated rendering and player modes. Compare asset preparation, geometry, material, terrain, lights and UI against fixed scenes. Measure CPU and GPU frame distributions and peak memory on identical hardware.
6. Implement account, assets, network, Team Create, publishing, diagnostics and add-on support. Use synthetic offline test cases and established libraries for authentication and transport. Keep live account operations separate from automated tests.
7. Validate the reference's desktop, web and mobile targets individually. Record unsupported backend capabilities, packaging and platform-specific tests.

## Completion evidence

For each change, keep a source reference, a reproducible behavioral check, and failure cases. Keep Rust reference code isolated from the Blood runtime. Record platform gaps explicitly. Compare editor startup, load/save, editing latency, Play, frame times and memory only after the two builds perform the same work on the same scenes. Use fixed simulation steps for reproducible correctness traces and real time for interactive performance. Preserve all timing runs and record toolchain, hardware, scene checksums and settings. A port is complete only after the supported workflows, automated tests, platform builds and application-level comparisons are verified.
