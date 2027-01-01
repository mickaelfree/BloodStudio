# Build a scene, test a rule and render a film

This is a Linux source preview. The [French walkthrough](DEMARRAGE.md) starts at **Plugins**. The stable ZIP predates this branch.

## Build in a fresh checkout

Follow [the native prerequisites](DESKTOP.md#build-and-verify). Use Blood 0.0.29, Clang 22, system Python 3 and the Luau sources from the pinned Rustudio tree. Set `LUAU_SRC` to its absolute `vendor/luau0-src` path. From the BloodStudio root run

```sh
make test-fusion PYTHON=/usr/bin/python3 LUAU_SRC="$LUAU_SRC"
```

This builds the GTK editor, CLI, standalone [ScultaBlood](../sculta/README.md) executable and the isolated Luau helper. The test drives a synthetic Wayland display. It verifies insertion, grouped undo and redo, script retention, rejection of invalid input, translation, reopening, Play and Bloodshot source export. Open **BloodStudio.desktop** for interactive use. Keep the build directory, bridge, examples and other sources together.

- **Sculta** generates an offline preview from a local model. Export the original mesh to GLB or add editable Parts. The Python adapter limits the conversion to 1,300 blocks. Two synthetic examples were checked with the installed Rustudio 0.11.3. It reopened ten quay Parts and twenty beacon Parts. Curved shapes are approximations.
- **Blood → Luau** previews a [restricted gameplay translation](../studio/transpile/README.md). Apply embeds the Blood source as a comment in Main. Manual edits to the generated Luau prevent regeneration. Code outside that block remains editable. Only Play starts Luau. Never put secrets in a script.
- **Film source** creates a standalone Bloodshot scene. **Bloodshot** uses a separate renderer to create a four-second 960 × 540 orbit at 24 fps. The snapshot sends only box transforms and colours, up to 8,192 parts. The film omits gameplay, text and external assets. Treat the geometry and all generated files as private unless you intend to share them.

The translator accepts one to eight functions. **Exemple naval** loads [three functions](../examples/naval.blood) that compute per-hit damage, a broadside and the remaining hull. The translator panel can also open a local Blood draft or save a new copy. Loading a draft is undoable and never changes Main until you apply the code.

The CLI accepts `build/bloodstudio --transpile examples/naval.blood`. The [MCP tool](../agents/README.md) takes source text and returns Luau. Neither operation runs the input. Run the independent comparison with `python3 -m unittest discover -s tests -p 'test_transpile*.py' -v` after building both compilers and the Luau helper.

### Independent Play check

Set `case_dir` to the new directory printed by `make test-fusion`. Run the following in a shell configured for local, offline Rustudio.

```sh
python3 tools/check_naval.py "$case_dir/naval.rbxlx" --rustudio "$(command -v rustudio)"
```

The check pins the entire synthetic document digest before replay. Both the BloodStudio GTK trace and a fresh Rustudio 0.11.3 process saw the script print 175 after reopening. Rustudio also counted 36 Parts, with zero errors and warnings. Its headless test uses LogService to read the output. The original source and translated functions were also compared independently on 30,258 integer results for the two initial examples and 27,872 for the naval module. These are correctness checks.

## Trailers of a game

`studio film` makes a whole trailer from a plan: takes of the real game, titles, passages and sound. See [studio/film](../studio/film/README.md). It uses Bloodshot `1109fe7` of 31 December 2026 when `bash studio/film/bloodshot/construire.sh --paquets` has built it, and makes its own montage otherwise. The section below is the older orbit of the editor window, still on Bloodshot `5c37f59`.

## Optional MP4 engine

Use a separate temporary directory. The pinned [Bloodshot build instructions](https://github.com/anomalyco/bloodshot/blob/5c37f59902df73a928a545329934458895f4ed81/docs/setup.md#linux-headless) describe the native dependencies. The Linux proof used Bloodshot's Blood 0.0.23 compiler, Clang 22, wgpu-native 29.0.1.1, FFmpeg and Mesa software Vulkan. Set `SHOT_REPO` to a trusted local Bloodshot checkout containing this commit and `WGPU_HOME` to the extracted wgpu-native directory. Keep the 0.0.26 environment for the first command only. The copy below leaves both source repositories unchanged.

```bash
set -euo pipefail
stage="$(mktemp -d)"
bash film/shot/renderer-source.sh > "$stage/studio_renderer.blood"
git -C "$SHOT_REPO" archive 5c37f59902df73a928a545329934458895f4ed81 | tar -x -C "$stage"
(
  cd "$stage"
  unset BLOOD_TOOLCHAIN BLOOD_OFFLINE
  ./scripts/bloodshot setup --no-oidn
  mv -n studio_renderer.blood src/examples/flagship/
  ./scripts/bloodshot build studio_renderer
)
test ! -e build/bloodstudio-shot
install -m755 "$stage/target/studio_renderer" build/bloodstudio-shot
BLOODSTUDIO_RENDER_TEST=1 make test-fusion PYTHON=/usr/bin/python3 LUAU_SRC="$LUAU_SRC"
```

Use a working Vulkan driver even for CPU tracing. A trusted local Mesa Lavapipe manifest at `build/mesa/lvp.json` can supplement system drivers if Vulkan driver variables are unset. The test machine used a relative library path in that manifest. Drivers and the renderer are excluded from the package. The editor refuses to replace an existing MP4. This run used no game accounts, network uploads or private scenes.

## What was measured

From the same build run the commands below. Each starts three fresh editors in isolated homes. Both workloads drive the same GTK interaction sequence and include file operations, script execution and export of Bloodshot source. The second additionally encodes a real MP4 via the editor.

```sh
python3 tools/measure_native.py --display-wrapper build/test-display --fusion --runs 3
python3 tools/measure_native.py --display-wrapper build/test-display --fusion --render --runs 3
```

| Linux x86-64 workload | Median sampled peak PSS | Median sampled peak RSS |
| --- | ---: | ---: |
| [Edit, test and export source](../results/fusion-edit-linux.json) | 72.9 MiB | 109.9 MiB |
| [Same sequence with software MP4 rendering](../results/fusion-linux.json) | 625.2 MiB | 722.9 MiB |

The sampler sums the editor and its descendants. PSS apportions shared pages. RSS may count those pages several times. Brief peaks can fall between samples. These scripted measurements include waits and omit driver allocations outside the process tree. They describe a synthetic scene on one Linux machine. They do not predict AI concurrency or comparative performance against Rustudio or Roblox Studio. See [visual comparison](VISUAL.md) for a separate, matched scene.

The reference for source parity is Rustudio 0.11.5. The installed reference used here is 0.11.3. Windows and macOS have not been tested with these tools.
