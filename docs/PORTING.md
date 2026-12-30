# Porting ledger

The reference is [rustudio 0.11.5](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df). The [inventory](upstream-files.csv) records the package, path, byte count and Git blob ID of 925 Rust files outside the vendor directory, including tests and build scripts. Verify a local checkout with `python3 tools/verify_upstream.py /path/to/rustudio`. File counts do not measure user-facing completeness.

## Current slice

| Area | Evidence | Remaining work |
| --- | --- | --- |
| Simulation clock and grass packing | Ported kernels and Rust reference drivers match the supplied vectors and long workloads. | Wire both into simulation and terrain rendering. |
| Scene history | Stable IDs, selection, transform, delete, undo and redo on a flat Workspace. | Hierarchies, property changes, groups and editor integration. |
| Scene export and reopen | Rustudio reads the example exports. The importer requires exact reserialization and rejects unsupported constructs. | General lossless XML read, write and preservation of unknown data. |
| Binary reader | Framing verified on 1,180 chunks. Class metadata verified on 104 type entries across four files. | Decode referents, parent links, properties, shared strings and write binary files. |
| Preview | Deterministic isometric SVG for anchored blocks. | Interactive camera, viewport, materials, lights, meshes, terrain and animation. |

The [Linux desktop](DESKTOP.md) now supports selection and editing of block scenes, inspection, a Luau buffer backed by local Rojo files and a handoff to Rustudio. Keep the double-click launcher working while the native port progresses. The [benchmark suite](PERFORMANCE.md) separates reader throughput, development cycles, AI delays, simulation and Windows measurements. Future comparisons should cover GUI startup, edit, save, Play, frame latency, memory and successful concurrent AI tasks under matching workloads. Preserve local copies and keep user projects and private measurements out of the public tree.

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
