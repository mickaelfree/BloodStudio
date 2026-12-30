# Rustudio source inventory

[Version 0.11.5](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/Cargo.toml) at [a00f0eb849499ad604bdab700d1cd259e004e2df](https://github.com/rustudio-org/rustudio/commit/a00f0eb849499ad604bdab700d1cd259e004e2df) contains 16 workspace packages. The [Git tree](https://api.github.com/repos/rustudio-org/rustudio/git/trees/836fae791299c4172efe1b0f42123279aa1fd3c1?recursive=1) contains 925 Rust files (46,355,930 bytes) outside `vendor/`. This includes tests, generated code, examples and build scripts. A further 1,334 Rust files under `vendor/` occupy 15,657,477 bytes. Shaders, Luau, native sources and assets are outside both figures.

## Package order

Rows follow dependency order. The links open each manifest at the pinned revision. Dependencies combine normal dependency entries across platforms and features, excluding test and build dependencies. They may include mutually exclusive platform choices. The table omits the `rustudio-` prefix.

| Package | Rust files | Bytes | Local dependencies | External packages |
| --- | ---: | ---: | --- | ---: |
| [account](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-account/Cargo.toml) | 36 | 1,304,176 | — | 15 |
| [luau-analysis](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-luau-analysis/Cargo.toml) | 2 | 7,432 | — | 1 |
| [fonts](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-fonts/Cargo.toml) | 2 | 9,077 | — | 1 |
| [reshade-fx](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-reshade-fx/Cargo.toml) | 13 | 350,100 | — | 0 |
| [core](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/Cargo.toml) | 100 | 4,475,793 | account | 32 |
| [addons](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-addons/Cargo.toml) | 12 | 206,664 | core | 4 |
| [net](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-net/Cargo.toml) | 41 | 965,196 | account, core | 34 |
| [physics](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-physics/Cargo.toml) | 35 | 2,299,456 | core | 8 |
| [render](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-render/Cargo.toml) | 50 | 3,257,063 | account, core, reshade-fx | 13 |
| [engine](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-engine/Cargo.toml) | 212 | 11,184,735 | account, core, fonts, physics, render | 34 |
| [profiler-ui](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-profiler-ui/Cargo.toml) | 14 | 301,735 | core, engine | 6 |
| [player](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-player/Cargo.toml) | 56 | 4,331,409 | account, core, engine, physics, profiler-ui, render | 27 |
| [rustudio](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/Cargo.toml) | 346 | 17,574,994 | account, addons, core, engine, luau-analysis, net, physics, player, profiler-ui, render | 51 |
| [android](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-android/Cargo.toml) | 2 | 9,045 | rustudio, core | 2 |
| [ios](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-ios/Cargo.toml) | 1 | 1,807 | rustudio, core | 1 |
| [web](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-web/Cargo.toml) | 3 | 77,248 | rustudio, core, render | 12 |

## Verification

The [upstream development guide](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/docs/DEVELOPING.md) and [CI workflow](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/.github/workflows/ci.yml) describe the source application. Run these commands in a checkout of the pinned Rust revision.

```sh
cargo test --workspace --tests --locked
cargo build --release --locked --bin rustudio
target/release/rustudio --self-test self-test.json
target/release/rustudio --stats place.rbxl
RUSTUDIO_DETERMINISTIC=1 RUSTUDIO_PERF_QUALITY=manual target/release/rustudio place.rbxl --play --fixed-dt 1/60 --shots 2,5,10 --screenshot shot.png
RUSTUDIO_PERF_QUALITY=manual target/release/rustudio place.rbxl --play --bench result.json --seconds 10
```

Use a local test place, fixed camera, identical device settings and cached assets. The fixed timestep is for visual comparisons. Measure frame times against real time after warming both builds. Keep the same GPU, drivers, window dimensions and quality. Repeat in alternating order and keep the raw reports.

## Integration risks

- Core data uses patched `rbx_dom_weak` and `rbx_binary`. Exercise save, reopen, property sharing, history and reference identity on synthetic places before benchmarking large files.
- Luau depends on local patches to `luau0-src`, `mlua-sys` and `mlua`. Compare API behavior and scheduler traces in controlled offline scenes.
- Physics depends on local patches to `rapier3d` and `parry3d`. Compare contact counts and poses over fixed steps.
- Rendering and the editor depend on modified `egui`, `epaint`, `egui-wgpu`, `egui_dock` and `winit`. Check layout and interaction traces in addition to GPU and frame timing.
- The workspace also overrides `rustls`. Use established audited libraries for network and credential handling. Keep integration tests offline with synthetic accounts and fixtures.
