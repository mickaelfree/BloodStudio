# Sources and modifications

BloodStudio is an unofficial derivative of [rustudio](https://github.com/rustudio-org/rustudio), by the rustudio contributors. This project has no affiliation with Roblox, Anomaly or the rustudio project. Rustudio's authors retain their rights. Distribution of this derivative is under the [GNU GPL version 3 only](LICENSE), as specified in the pinned workspace manifest.

On 30 December 2026 the project translated two CPU routines to Blood, extracted standalone Rust reference drivers, adapted the grass fixture loader, and added a command-line scene editor, structural readers, new tests and benchmarks. This tree preserves the original license and supplies source code for the changes. No Roblox Studio content, third-party games or account material is required to run the included examples.

- The reference is [rustudio 0.11.5 at a00f0eb](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df). See the [clock](modules/fixed_sim/README.md) and [grass](modules/grass_pack/ORIGIN.md) notices for precise file history.
- The [scene model](studio/scene) implements a restricted set of editing operations independently. The upstream [document model](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/doc.rs) and [history](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/doc_history.rs) cover substantially more cases.
- Binary layout references include [rbx_binary](studio/inspect/README.md) by the Rojo developers, [MIT](studio/inspect/LICENSE-rbx_binary.txt).
- The vendored [XML scanner](studio/vendor/xml) comes from [Blood v0.0.26](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/pkg/xml) by Anomaly, [MIT](studio/vendor/xml/LICENSE). Its own test files are omitted. Blood is installed separately by the developer.
- [LZ4 block decoder](studio/vendor/lz4) from [Blood v0.0.26](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/pkg/lz4) by Anomaly, [MIT](studio/vendor/lz4/LICENSE). This tree supplies a local manifest.

The Agents kit adds a Node.js editor, CLI and MCP server for local Rojo projects. Its Linux load tests use the installed Rustudio 0.11.3 executable separately from the pinned kernel sources. The public Jump Lab project, film artwork, rendering source and synthesized score accompany this distribution. BloodStudio’s custom lettering takes visual inspiration from Blood. The film uses its own artwork and measurement data.

## Native desktop changes · 30 December 2026

The Blood editor, input handling, camera, sample course, collision controller and document changes are distributed under GPL-3.0-only. The reference for the controller constants is rustudio-core/src/mech.rs at the revision above. The editor links to system GTK 4, GtkSourceView 5 and Cairo via a C adapter.

The separate Luau executable uses the open-source MIT-licensed [luau0-src 0.23.0+luau745](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df/vendor/luau0-src) from the pinned Rustudio tree. Copyright 2022–2025 Aleksandr Orlenko, 2019–2024 Roblox Corporation, 1994–2019 Lua.org, PUC-Rio. Its complete used source subset, MIT license and patch notice accompany the Linux executable in build/luau-source.zip. See tools/build_luau.py for the pinned digest and compiler options. The desktop video is generated from the included scene by the [GTK input trace](film/desktop).
