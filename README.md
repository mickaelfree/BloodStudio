<div align="center">
  <img src="docs/media/bloodstudio.png" width="72" alt="BloodStudio logo">
  <h1>BloodStudio</h1>
  <p><strong>Edit block scenes and Luau scripts for Roblox projects on Linux.</strong></p>
  <p>
    <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip"><strong>↓ Download Linux x86-64</strong></a> &nbsp; · &nbsp;
    <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4"><strong>▶ Watch the 26-second demo</strong></a> &nbsp; · &nbsp;
    <a href="docs/DEMARRAGE.md">Français</a>
  </p>
  <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4">
    <img src="docs/media/preview.gif" width="800" alt="In BloodStudio, a new block slides between two posts and stretches into an arch over the bridge.">
  </a>
  <p>French interface · English demo captions · <a href="docs/media/BloodStudio.fr.srt">French subtitles</a> · GPL-3.0-only</p>
</div>

## Try it in a minute

1. **Extract the [Linux preview](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip)** and double-click **BloodStudio.desktop**. The Blood engine is included. Check the [GTK dependencies](docs/DESKTOP.md) and [archive checksum](downloads/SHA256SUMS).
2. **Build the missing arch.** Open **Éditeur de scènes**, select a post on the left and press **Ajouter**. Drag the new block between the posts. Set its Z dimension to 9.2, then click **Redimensionner**. Export a new .rbxlx file.
3. **Beat [Jump Lab](examples/JumpLab).** Open **Défi Jump Lab**. The last ledge is 11 studs high. Change the jump height from 8 to 16, save with Ctrl+S and build with Ctrl+B. Rojo 7 is required to build. **Jouer** opens the copy in Rustudio.

**Enjoyed the demo?** Star BloodStudio on GitHub to follow the port, or [tell us what you tried](https://github.com/mickaelfree/BloodStudio/issues).

## What works today

BloodStudio is an experimental, independent port of [Rustudio](https://github.com/rustudio-org/rustudio) to [Blood](https://github.com/anomalyco/blood). The desktop interface uses Python and GTK 4. The Blood engine edits small anchored block scenes and checks file structure. It can inspect binary places but cannot yet rewrite arbitrary RBXL files. Play requires a separate Rustudio installation.

[Desktop guide](docs/DESKTOP.md) · [Benchmark methods](docs/PERFORMANCE.md) · [Windows timing kit](tools/windows) · [Porting ledger](docs/PORTING.md)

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
