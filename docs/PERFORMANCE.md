# Performance experiments

The report is an offline HTML file. The default `make dashboard` reads the [public measurements](../results/parallel-linux.json) for two generated scenes, plus two 30-pair Rust and Blood kernel runs. It writes build/Comparatif.html. A browser can open it directly without a server. JSON includes the raw results. The CSV button exports the file analysis summaries.

## Native Linux editor memory

Three fresh runs of the [GTK trace](../studio/native/exercise.h) on Linux x86-64 with Blood 0.0.26 at release optimization level 3, GTK 4.24.2, GtkSourceView 5.22 and Cairo. The [raw report](../results/desktop-linux.json) includes the exact executable hashes. The 38 steps cover Sky Islands, inspector changes, XML export and reopen, Luau, Play, clipboard edits, three window snapshots, two synthetic binary files cancellation of both upload forms and opening and dismissing the account settings. There was no browser or network sign-in during memory sampling. The headless display and the sampler were excluded. These figures are peaks during the trace. They cannot establish idle memory or agent capacity.

| Run | Peak RSS (MiB) | Peak PSS (MiB) | Samples |
| --- | ---: | ---: | ---: |
| 1 | 121.1 | 74.0 | 1260 |
| 2 | 121.5 | 74.2 | 1334 |
| 3 | 121.8 | 74.3 | 1395 |

The Linux sampler targets a 5 ms interval. It sums smaps_rollup for the editor and its descendants. RSS includes shared pages for every process. PSS apportions them. The short-lived Luau process was observed in each run, though brief peaks may fall between samples. The test includes scheduled waits and captures. Its elapsed time cannot be used to calculate editor speed. GPU memory, concurrent agents and live games require separate tests. See [reproduction instructions](DESKTOP.md). No equivalent Rustudio or official Roblox Studio GUI trace was recorded.

This workload differs from the earlier 23-step test, and shared-page accounting depends on other processes. No change in efficiency can be inferred from that earlier result. The [desktop screenshot comparison](VISUAL.md) measures rendering differences only. MCP, Rojo and external AI client processes are outside the 38-step run.

## File analysis on Linux

```sh
python3 tools/parallel_bench.py /path/to/rustudio --api /path/to/api-dump.json
python3 tools/dashboard.py --parallel build/parallel.json
```

Use the native executable and an appropriate API dump. The included series used Rustudio 0.11.3 on an i9-9900K. The isolated kernels target the separately pinned Rustudio 0.11.5 source. Set --cpu, --ram, --available and --rustudio for other machines and versions. The defaults describe the recorded machine and a conservative example of available memory.

The workloads count Parts and Workspace in scenes with 300 and 3,000 blocks. The optional --private-place and --expected-modules flags add a local binary using an independently known ModuleScript count. This project publishes generated scene data only. Retain private reports outside the repository.

Each measurement launches a fresh command-line process. Rustudio loads a document and adds services. BloodStudio scans XML or decodes the class records. The answer is checked on every run. Report separately the median, nearest-rank p95, per-process peak resident memory and throughput across waves. The benchmark includes startup and excludes file generation and the validation harness. A high count rate gives no guarantee of fast Play or code generation.

## Code changes and Play

- `tools/check_cycle.py --help` documents the replay inputs. Use only a trusted project with local scripts. Each measured replay writes one change in a temporary project, runs Lune, builds with Rojo, postprocesses with Lune and checks the binary using one of the two readers. The order alternates within pairs. Measured local times exclude AI response time. The UI can reconstruct a time estimate with previously recorded AI intervals. The default replay count is ten pairs per edit.
- `python3 tools/play_bench.py path/to/trusted.rbxl --max-workers 4` starts eight Rustudio sessions per concurrency level. Each runs 180 fixed steps without rendering, with a temporary home. The program fails on script errors or incomplete runs. This executes the place. Only use trusted files.
- `python3 tools/dashboard.py --parallel build/parallel.json --cycles build/cycles.json --play build/play.json` includes the optional project measurements. Keep the generated HTML private when its inputs are private. The calculator assumes one remote AI call per turn. Its quota, memory and parallel slot inputs are adjustable assumptions. It never uses a file reader as a substitute for an editor or agent.
- The [Windows kit](../tools/windows/README.md) records manual opening, Play and AI response intervals. Import trials.csv locally. Only compare matching scenarios and modes on the same host. Windows working set samples and Linux wait4 peak RSS have different collection methods. A blank entry means no measurement. The Windows UI needs validation on Windows.

The dashboard covers individual tasks. It supplies no end-to-end rendering or general engine speed claim.
