# BloodStudio

An experimental port of [Rustudio](https://github.com/rustudio-org/rustudio) to [Blood](https://github.com/anomalyco/blood). The Linux desktop build edits small scenes and Luau projects. GTK 4 and Python provide the interface, Blood handles scene edits and structural checks, and Rustudio runs Play.

![The skybridge example rendered by BloodStudio with the selected lintel in coral](docs/skybridge.svg)

## Launch the desktop editor

In a prepared Linux bundle, double-click **BloodStudio.desktop**. In a source checkout, install the [desktop dependencies](docs/DESKTOP.md) and build once with `make desktop` using the compiler below. Open the sample, edit a block, inspect a local place or build a trusted Rojo project. The launcher includes an offline performance dashboard and an optional application menu shortcut.

[Desktop guide](docs/DESKTOP.md) · [Benchmark methods](docs/PERFORMANCE.md) · [Windows timing kit](tools/windows)

## Try the editor from a shell

Use Linux with Clang 16+, LLD, Make, curl and tar. The example below installs the pinned Blood 0.0.26 release into a temporary directory after checking its SHA-256 digest. If that version is already on your PATH, start at `make example`.

```sh
toolchain="$(bash tools/install-blood.sh)" || exit 1
export PATH="$toolchain:$PATH"
make example
build/bloodstudio --stats build/skybridge.rbxlx
printf 'select 11\nmove 0 1 0\n' | build/bloodstudio --edit build/skybridge.rbxlx - > build/raised.rbxlx
```

Open `build/skybridge.svg` in a browser to see the preview. Rustudio can open the exported place. Redirect edits to a **new file** because the shell truncates its output before the editor reads its input.

| Command | Current behavior |
| --- | --- |
| `--export FILE.scene` | Create a place from [scene commands](studio/scene/README.md). Select, move, scale, delete, undo and redo are supported. |
| `--preview FILE.scene` | Generate a static isometric SVG with the selection highlighted. |
| `--edit OWN.rbxlx FILE.scene` | Reopen [strictly supported exports](studio/import_scene/README.md), apply commands and print XML. Inputs with unrepresentable fields or different formatting are rejected. |
| `--stats FILE.rbxlx` | Count XML instances by class and report maximum depth. Also accepts RBXMX models. |
| `--inspect FILE.rbxl` | List binary chunk boundaries and compression hints in RBXL and RBXM. |
| `--classes FILE.rbxl` | Decode raw, LZ4 or Zstandard INST records and check the class and instance totals. |

Use `-` as the scene command file to read standard input. The [binary inspector](studio/inspect/README.md) and [XML scanner](studio/xml_stats/README.md) never execute scripts. Use disposable files while the port and compiler are experimental.

## What has been measured

Two isolated kernels from the Rustudio source tree have functional Rust and Blood drivers. Median process times below pool 60 interleaved pairs per workload on one Core i9-9900K. Both compilers targeted the local CPU with optimization level 3. Rust used normal release integer semantics.

| Workload | Rust | Blood | Change in median time |
| --- | ---: | ---: | ---: |
| 10,000,000 simulation clock updates | 123.89 ms | 116.84 ms | −5.7% |
| 4,194,304 grass blades packed | 102.74 ms | 65.20 ms | −36.5% |

[Raw samples, repeatability and compiler settings](results/README.md) include a second comparison with checked Rust arithmetic. The two kernels run separately from the editor. The [parallel reader measurements](results/parallel-linux.json) cover 640 validated command-line queries. There is no equivalent whole-editor, GPU or game benchmark across all three implementations.

## Verify

Add Python 3.10+ and Rust (tested with rustc 1.99.0). Run from the repository root.

```sh
make test
make bench BENCH_ARGS="--pairs 30 --warmups 4"
# Optional integration check with an existing Rustudio install
make test RUSTUDIO="$(command -v rustudio)"
```

An optional `FIXTURES` directory enables [four independent binary fixture checks](studio/inspect/README.md). The CI workflow checks the source and tests on pushes to main and pull requests. A manual workflow run also writes the runner's raw timings as an artifact.

## Port status

The reference contains [16 workspace packages](docs/UPSTREAM.md). General binary editing, a fully native interface, built-in Luau execution, physics, hardware rendering, collaboration and other platforms remain in progress. Follow [the implementation plan](docs/PORTING.md) to see which pieces have working tests.

[GPL-3.0-only](LICENSE) · [Attribution and changes](NOTICE.md) · Unofficial project
