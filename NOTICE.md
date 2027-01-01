# Sources and modifications

BloodStudio is an unofficial derivative of [rustudio](https://github.com/rustudio-org/rustudio), by the rustudio contributors. This project has no affiliation with Roblox, Anomaly or the rustudio project. Rustudio's authors retain their rights. Distribution of this derivative is under the [GNU GPL version 3 only](LICENSE), as specified in the pinned workspace manifest.

On 30 December 2026 the project translated two CPU routines to Blood, extracted standalone Rust reference drivers, adapted the grass fixture loader, and added a command-line scene editor, structural readers, new tests and benchmarks. This tree preserves the original license and supplies source code for the changes. No Roblox Studio content, third-party games or account material is required to run the included examples.

- The reference is [rustudio 0.11.5 at a00f0eb](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df). See the [clock](modules/fixed_sim/README.md) and [grass](modules/grass_pack/ORIGIN.md) notices for precise file history.
- The [scene model](studio/scene) implements a restricted set of editing operations independently. The upstream [document model](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/doc.rs) and [history](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/doc_history.rs) cover substantially more cases.
- On 30 December 2026 the read-only inspector adapted single-selection arrow navigation from [Rustudio Explorer](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/src/explorer.rs#L1099-L1156) by the Rustudio contributors (GPL-3.0-only). The GTK controls use binary preorder and adapt [visible range selection](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/src/explorer.rs#L2043-L2064) from the same source.
- Binary layout references include [rbx_binary](studio/inspect/README.md) by the Rojo developers, [MIT](studio/inspect/LICENSE-rbx_binary.txt).
- `studio/api/defaults.blood` holds what a new object holds, made from `rbx_dom_lua/src/database.json` of [rbx-dom](https://github.com/rojo-rbx/rbx-dom) at acc1dc23ee7d9c29fe68a0860389c0ee2a4daef4 by the Rojo developers, [MIT](studio/inspect/LICENSE-rbx_binary.txt).
- The vendored [XML scanner](studio/vendor/xml) comes from [Blood v0.0.26](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/pkg/xml) by Anomaly, [MIT](studio/vendor/xml/LICENSE). Its own test files are omitted. Blood is installed separately by the developer.
- [LZ4 block decoder](studio/vendor/lz4) from [Blood v0.0.26](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/pkg/lz4) by Anomaly, [MIT](studio/vendor/lz4/LICENSE). This tree supplies a local manifest.
- The [shape reader](studio/mesh) is checked against [Rustudio 0.11.5](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df), GPL-3.0. Its Draco part follows draco-core 2.3.3, Apache-2.0. Pictures are decoded by the `image` package of Blood 0.0.26 by Anomaly, MIT.
- [Sculta 0.6.0](https://github.com/wrong-nebula/sculta/tree/36d0cfe89252ebdfd3bd8918f3783af2e897d275) by its contributors, MIT, was read for its list of operations. The words of the models follow it; no code of this version was copied. `sculta/` also uses the `image` package of Blood by Anomaly, MIT. The models of `examples/models` are original.
- The [renderer](studio/render) adapts formulas from Rustudio 0.11.5 at the same revision: shader.wgsl, postfx.wgsl, effects.rs, lightgrid.rs and lighting.rs, GPL-3.0.

The Agents kit adds a Node.js editor, CLI and MCP server for local Rojo projects. Its Linux load tests use the installed Rustudio 0.11.3 executable separately from the pinned kernel sources. The public Jump Lab project, film artwork, rendering source and synthesized score accompany this distribution. BloodStudio’s custom lettering takes visual inspiration from Blood. The film uses its own artwork and measurement data.

## Native desktop changes · 30 December 2026

The Blood editor, input handling, camera, sample course, collision controller and document changes are distributed under GPL-3.0-only. The reference for the controller constants is rustudio-core/src/mech.rs at the revision above. The editor links to system GTK 4, GtkSourceView 5 and Cairo via a C adapter.

The separate Luau executable uses the open-source MIT-licensed [luau0-src 0.23.0+luau745](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df/vendor/luau0-src) from the pinned Rustudio tree. Copyright 2022–2025 Aleksandr Orlenko, 2019–2024 Roblox Corporation, 1994–2019 Lua.org, PUC-Rio. Its complete used source subset, MIT license and patch notice accompany the Linux executable in build/luau-source.zip. See tools/outils/luau.blood for the pinned digest and compiler options. The desktop video is generated from the included scene by the [GTK input trace](film/desktop).

The [screen pictures](studio/ui/fonts/README.md) use reduced copies of free fonts under the SIL Open Font License 1.1 and the Apache License 2.0; authors and licenses are listed there.

The Linux desktop menu definitions, ribbon order and dark theme were adapted on 30 December 2026 from Rustudio contributors’ src/studio_ui.rs, src/studio_ribbon.rs, src/account_ui.rs and crates/rustudio-engine/src/theme.rs at a00f0eb849499ad604bdab700d1cd259e004e2df under GPL-3.0-only. The [Tabler paths](studio/native/tabler.h) are derived from the bundled Tabler fonts. Copyright 2020–2026 Paweł Kuna, [MIT license](studio/native/LICENSE-Tabler). The [generator](tools/tabler.py) describes regeneration. The desktop uses system libcurl and Jansson for HTTPS and JSON, and libsoup 3 for the OAuth loopback callback. These system libraries are not included. No reference screenshots or Roblox artwork are distributed.

## Modeling, gameplay and film tools · 30 December 2026

The vendored Linux `luau` and `luau-analyze` binaries come from the official [Luau 0.745](https://github.com/luau-lang/luau/releases/tag/0.745) release, MIT. They type-check and run Luau generated from Blood game scripts.

The separately compiled [ScultaBlood](sculta/README.md) program adapts parts of [Sculta 0.4.7](https://github.com/wrong-nebula/sculta/tree/72f85d57e766fcaab7cf7d23e638c77cd653566a) by the Sculta contributors. It retains [GPL-3.0-or-later](sculta/LICENSE). The editor, adapter, translator and film source generator use GPL-3.0-only.

The [audio tools](studio/audio/README.md) call Blood 0.0.26 `pkg/audio` and `pkg/audio.sfx` by Anomaly for synthesis, WAV I/O and loudness measurement. OGG and MP3 are read and written in Blood; FFmpeg is only a witness in the tests.

Thumbnail, VFX sheet and particle-frame algorithms were adapted on 30 December 2026 from Mickael's private Roblox-Factory-Blood sources. BloodStudio keeps those operations local: API keys stay in the environment, and nothing is uploaded to Roblox. The later Périgée VFX presets and ship-interior generator are original BloodStudio work built on that raster and sheet pipeline.

The CABAC tables of `studio/clip` hold the numbers of the H.264 standard, read in [OpenH264](https://github.com/cisco/openh264), copyright Cisco Systems, BSD 2-Clause. No code was copied.

The optional external renderer targets [Bloodshot](https://github.com/anomalyco/bloodshot/tree/5c37f59902df73a928a545329934458895f4ed81), copyright 2026 Anomaly, MIT. The montage of `studio film` targets [Bloodshot at 1109fe7](https://github.com/anomalyco/bloodshot/tree/1109fe730da28542df982c8d6bfe0d7a88018ce1), 31 December 2026, MIT, with Blood 0.0.30 and wgpu-native 29.0.1.1; [construire.sh](studio/film/bloodshot/construire.sh) fetches them on request. The renderer build uses wgpu-native, Vulkan and FFmpeg. These external components, drivers and compiled renderer are excluded from this source change and the Linux packaging script.

## Tables et noms repris · 1 January 2027

- The number tables of the MP3 norm in [mp3_tables.blood](studio/audio/mp3_tables.blood) keep the layout of [minimp3](https://github.com/lieff/minimp3), public domain (CC0). Its code was not copied.
- [`references/api.txt`](references/api.txt): names, types and rules taken from Roblox/creator-docs, revision 589c6d4227f1c89145ba8735f279362ae51233cc, Creator Documentation by Roblox Corporation and contributors, CC BY 4.0. Sentences removed.
- [`studio/judge/old_names.blood`](studio/judge/old_names.blood): old names and types made from `references/api.txt`, same source and license (Roblox/creator-docs, CC BY 4.0). Sentences removed.
- `studio/api/forgotten.blood`: names that this reference forgets, read from version 1.0.966 of the package @rbxts/types, MIT. Names only.
- [Inter](studio/film/lettres), the letters of the films' screens: The Inter Project Authors, SIL Open Font License 1.1.
- The line merge of [studio/git](studio/git) (`diff.blood`, `blend.blood`) is rewritten in Blood from LibXDiff as shipped in Git 2.43, Copyright (C) 2003-2006 Davide Libenzi and Johannes E. Schindelin, LGPL-2.1-or-later. Its histogram comes from JGit, Copyright (C) 2010 Google Inc. and other copyright owners, [Eclipse Distribution License 1.0](studio/git/LICENSE-histogram.txt).
- The H.264 tables of [avc_tables.blood](studio/media/avc_tables.blood) (CABAC states, CAVLC codes, default weights) are adapted from [OpenH264](https://github.com/cisco/openh264) at d6f1960cdd746f6dc2702d90a4162d483b932782, Copyright (c) 2013, Cisco Systems, [BSD 2-Clause](studio/media/LICENSE-openh264.txt). The reader itself was written in Blood from the standard.
- The curves of [studio/fbx](studio/fbx) are adapted from [ufbx](https://github.com/ufbx/ufbx/tree/29903ab594e6c569e41ec1bf683aff23a5356116), copyright 2020 Samuli Raivio, [MIT](studio/fbx/LICENSE-ufbx.txt); its model and movements follow the same order of steps.
- [`studio/mesh/meshopt.blood`](studio/mesh/meshopt.blood) is rewritten from the reference decoder of [meshoptimizer](https://github.com/zeux/meshoptimizer) 1.3.0, Arseny Kapoulkine and Jasper St. Pierre, [MIT](studio/mesh/LICENSE-meshoptimizer.txt).
- The solver of [studio/tuiles](studio/tuiles) (`wave.blood`, `like.blood`) is rewritten in Blood from [WaveFunctionCollapse](https://github.com/mxgmn/WaveFunctionCollapse) at de7d22e705e816b62b4d613199d0463820fcaef3, Copyright (c) 2016 Maxim Gumin, MIT.
