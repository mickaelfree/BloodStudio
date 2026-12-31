<div align="center">
  <img src="docs/media/wordmark.svg" width="475" alt="BloodStudio">
  <p><strong>Edit a 3D world, write Luau and press Play. A native desktop port of Rustudio in progress.</strong></p>
  <p>
    <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip"><strong>↓ Download for Linux x86-64</strong></a> &nbsp; · &nbsp;
    <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/editor.mp4"><strong>▶ Watch the editor in 24 seconds</strong></a> &nbsp; · &nbsp;
    <a href="docs/DEMARRAGE.md">Français</a> &nbsp; · &nbsp;
    <a href="docs/AGENTS.md">MCP &amp; CLI</a>
  </p>
  <a href="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/editor.mp4">
    <img src="docs/media/editor.png" width="1040" alt="Sky Islands in the Linux BloodStudio window. The bridge is selected in the 3D viewport, Explorer and Properties.">
  </a>
  <p><a href="film/desktop">Recording method</a> · <a href="downloads/SHA256SUMS">Checksums</a> · <a href="docs/PORTING.md">Port status</a> · GPL-3.0-only</p>
</div>

**[Blood Photo](docs/PHOTO.md) · Linux source preview** — Open **Plugins → Blood Photo** to turn a clean viewport capture or your own PNG into a thumbnail or an icon. Adjust framing, light, rays and bloom. Export a new PNG or let a scoped MCP client produce variants and review small previews with your permission. [Validation and measurements](docs/ATELIER.md).

**Source branch preview** · [Build and test the new Plugins tools](docs/FUSION.md). Insert a Sculta model, translate Blood gameplay functions to Luau, then render the scene with Bloodshot. The Linux download above still contains the previous desktop release.

**New: one `studio` command for whole games** · Blood code, maps and screens in, one Roblox place out. Read the [architecture and swarm guide](docs/ARCHITECTURE.md) (French).

```sh
make game-tools              # after tools/cloud-setup.sh
build/studio new MyGame
build/studio test MyGame     # game rules as native Blood
build/studio play MyGame     # play the whole game offline and check the result
build/studio make MyGame     # game, icon, thumbnail, sounds, videos and metrics
build/studio build MyGame    # MyGame/build/MyGame.rbxlx, open it in Roblox Studio

# A game that already exists on Roblox (details: docs/ROBLOX.md)
export ROBLOX_API_KEY=...       # Open Cloud key, never stored
build/studio pull Mine 123456   # download the place as a project
build/studio convert Mine         # rewrite its Luau scripts in Blood; --to luau goes back (docs/CONVERSION.md)
build/studio build Mine         # list the changes, write build/Mine.rbxl
build/studio push Mine          # send a draft; --live 123456 publishes it
```

## Launch the desktop editor

Extract the entire Linux archive. Double-click **BloodStudio.desktop** or open the **BloodStudio** executable inside **build**. The prebuilt editor uses GTK 4.12+, GtkSourceView 5, libcurl, Jansson, libsoup 3.2+ and a recent Linux x86-64 system. See [desktop requirements](docs/DESKTOP.md) for details. Native Windows and macOS builds are pending.

1. Expand **Workspace** in **Explorer** and select **Pont 02**. Drag it or edit its dimensions in **Properties**. Right-drag to orbit and scroll to zoom.
2. Choose **Home → Script**, edit the numbers in `Color3.fromRGB` and press **F5**. Move with WASD, ZQSD or the arrows and jump with Space.
3. Press Escape to return to the original scene. **File → Save to File As** creates a fresh RBXLX file. Choose an unused filename.
4. To work with an agent, click **MCP**. Choose **Jump Lab** or a Rojo manifest, create a named copy and use **Copy MCP JSON**. Your MCP client edits that copy. **Build copy (.rbxl) → Inspect build** opens its binary hierarchy. This workflow needs Node.js 24+ and Rojo 7. It is separate from the Sky Islands document.

**Sign in** on the right of the ribbon opens the [Roblox account menu](docs/DESKTOP.md#sign-in-with-roblox-on-linux). Local testing requires a public OAuth client ID. The editor asks for profile access only. Browser handoff and profile responses have been tested with simulated data.

**File → Publish** (Alt+P) opens a confirmation dialog for the editable scene. A supported binary Place has its own **Publish .rbxl…** button in the inspector. Both default to an unpublished version on an existing Roblox Place. **The upload replaces the entire content in that version. Use a test Place.** [Open Cloud setup and limitations](docs/DESKTOP.md#send-a-version-to-an-existing-roblox-place). Tested offline with simulated responses only.

This preview can edit its own block scenes with one optional server script. **General Roblox games are still read-only or unsupported.** The six tabs follow Rustudio’s layout. Grey commands are unavailable. The [visual comparison](docs/VISUAL.md) covers the same synthetic scene in both editors. The captured Play sequence runs at half speed for readability.

### What runs in Blood

The main executable, editor commands, camera, perspective projection, selection, history, scene model, XML workflows and static-block controller use Blood. The GTK widgets, Cairo drawing calls, OAuth and Open Cloud transport use C. The MCP server uses Node.js. A separate C++ process runs open-source Luau once at Play start. It exposes a small Workspace API. Offline editing needs no Rustudio installation, browser or local server.

Three [Linux desktop traces](results/desktop-linux.json) recorded median peak memory of **121.5 MiB RSS** and **74.2 MiB PSS** during editing, captures and Play. These are two ways of accounting for the same memory. There is no matched editor speed or RAM comparison yet. [Method and limits](docs/PERFORMANCE.md)

## Optional agent tools

[Download the Agents kit](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Agents.zip) · [Watch the 56s agent film](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [Film source and score](film) · [French subtitles](docs/media/BloodStudio.fr.srt)

## Try Jump Lab without installing anything

**[Download BloodStudio.html](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio.html)** and double-click the saved file. Edit the three Luau scripts, make a copy and export a Roblox XML place. All edits stay in your browser. Download your files before clearing browser storage. For real MCP access, Rojo builds and your own projects, use the Agents kit below.

## Try it with your agent

1. **Open Jump Lab.** Install [Node.js 24+](https://nodejs.org/en/download) and [Rojo 7](https://github.com/rojo-rbx/rojo/releases/tag/v7.7.1). Extract the [Agents kit](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Agents.zip). Double-click the launcher for your system.
2. **Connect your client.** Click **New agent copy**, name it `jump`, select it, then use **CLI & MCP → Copy JSON**. Add the generated entry to your AI client. Give each agent a separate copy.
3. **Give it a real task.** Try the prompt below. Review the diff and open the resulting `build/BloodStudio.rbxl` in Roblox Studio for a playtest.

> Read the Jump Lab scripts. The final ledge is 11 studs high. Raise the jump from 8 to 16 studs in this copy, build the place and report the verified instance count.

| Agents kit | Launcher | Verification |
| --- | --- | --- |
| Linux | `BloodStudio-Agents.desktop` | CLI, MCP and builds tested on x86-64 |
| Windows | `BloodStudio-Agents.cmd` | Native test pending |
| macOS | `BloodStudio-Agents.command` | Native test pending |

The [local pipeline](docs/PIPELINE.md) installs pinned Rojo 7 and Lune, then builds and playtests an agent copy. The same tree includes Blood tools for layered PNG editing, thumbnail briefs, 16-frame VFX sheets, a parametric Périgée VFX chain and seeded ship-interior plans.

The [portable editor](docs/AGENTS.md) runs locally in your browser. The HTTP handler and UI logic were exercised in memory. An end-to-end browser launch still needs verification. Bring your own AI client. BloodStudio does not start a model, merge changes or publish games.

## Three agents, three builds

In [one timed run](results/agent-live.json), three AI agents worked on separate copies of [Jump Lab](examples/JumpLab). They changed the jump height, enlarged the HUD text and shortened the finish flash. All three builds passed their structural checks in **6.365 seconds** from the first read to the last result. The copies and agent sessions were ready before timing started.

## How many workers should I run?

**Eight was the fastest BloodStudio setting we measured on this PC.** At eight MCP workers, the Blood check reached **439 cycles/s** with a sampled peak of **684 MiB**. The Rustudio check reached **153 cycles/s** and **798 MiB**. At sixteen, BloodStudio fell to 398 cycles/s and peaked at 1,316 MiB.

[![Scripted Jump Lab load test. Cycles per second and peak RAM for BloodStudio, Rustudio and the portable reader at one to sixteen concurrent workers.](docs/media/agent-results.svg)](results/AGENTS.md)

The **2.88×** throughput ratio at eight workers applies to a scripted read, edit, Rojo build and structure check on Linux. Blood checks classes while Rustudio also loads the document. The test excludes AI inference, the game runtime and the graphical editors. It does not establish a maximum AI agent count. Official Roblox Studio has no matched result yet.

[Full results and reproduction steps](results/AGENTS.md) · [Raw native data](results/agent-linux.json) · [Portable data](results/agent-portable.json) · [Windows timing kit](tools/windows)

**Did it help with your game?** Star BloodStudio on GitHub or [share a reproducible example](https://github.com/mickaelfree/BloodStudio/issues).

## What works today

BloodStudio is an experimental, independent port of [Rustudio](https://github.com/rustudio-org/rustudio) to [Blood](https://github.com/anomalyco/blood). The Agents kit uses Node.js for the editor, CLI, MCP and a portable RBXL reader. A full checkout can use the native Blood checker.

The Linux download also includes **BloodStudio-Tools.desktop**, the previous Python GTK utilities for local Rojo projects, inspection and external Rustudio handoff. Keep these separate from the native editor when comparing performance.

[Desktop guide](docs/DESKTOP.md) · [Benchmark methods](docs/PERFORMANCE.md) · [Porting ledger](docs/PORTING.md)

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
| `--ui-preview FILE.ui` | Preview a [declarative Roblox UI](studio/ui/README.md) as SVG at phone, tablet, PC or console size. |
| `--ui-export FILE.ui` | Export that UI as an RBXLX place under StarterGui. `--ui-rbxm`, `--ui-png` and `--ui-rojo` are also available. |
| `build/bloodstudio-audio` | Procedural SFX, music loops, WAV editing, Roblox loudness checks and OGG/MP3 export. See [studio/audio](studio/audio/README.md). |

Use `-` as the scene command file to read standard input. The [binary inspector](studio/inspect/README.md) and [XML scanner](studio/xml_stats/README.md) never execute scripts. Use disposable files while the port and compiler are experimental.

## Isolated Rust and Blood benchmarks

Two isolated kernels from the Rustudio source tree have functional Rust and Blood drivers. Median process times below pool 60 interleaved pairs per workload on one Core i9-9900K. Both compilers targeted the local CPU with optimization level 3. Rust used normal release integer semantics.

| Workload | Rust | Blood | Change in median time |
| --- | ---: | ---: | ---: |
| 10,000,000 simulation clock updates | 123.89 ms | 116.84 ms | −5.7% |
| 4,194,304 grass blades packed | 102.74 ms | 65.20 ms | −36.5% |

[Raw samples, repeatability and compiler settings](results/README.md) include a second comparison with checked Rust arithmetic. The two kernels run separately from the editor. The [parallel reader measurements](results/parallel-linux.json) cover 640 validated command-line queries. There is no equivalent whole-editor, GPU or game benchmark across all three implementations.

## Verify

Add Python 3.10+ and Rust (tested with rustc 1.99.0). Run from the repository root.

```sh
make tools
make test
ROJO_BIN="$(command -v rojo)" node --test --test-isolation=none tests/*.test.mjs
make pipeline
make bench BENCH_ARGS="--pairs 30 --warmups 4"
# Optional integration check with an existing Rustudio install
make test RUSTUDIO="$(command -v rustudio)"
```

An optional `FIXTURES` directory enables [four independent binary fixture checks](studio/inspect/README.md). The CI workflow checks the source and tests on pushes to main and pull requests. A manual workflow run also writes the runner's raw timings as an artifact.

## Port status

The reference contains [16 workspace packages](docs/UPSTREAM.md). General place editing, full Luau services, rigid-body physics, GPU rendering, collaboration and other platforms remain in progress. Follow [the implementation plan](docs/PORTING.md) to see which pieces have working tests.

[GPL-3.0-only](LICENSE) · [Attribution and changes](NOTICE.md) · Unofficial project
