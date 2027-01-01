# How many tasks can run at once?

For the [Jump Lab](../examples/JumpLab) sample, **three AI agents** completed three separate source changes concurrently. In a separate load test, **eight local MCP workers** gave the highest BloodStudio throughput of the five settings we measured. The two numbers answer different questions.

## Timed AI example

| Assignment | Change | Time from read to verified build | File size |
| --- | --- | ---: | ---: |
| Jump height | 8 → 16 studs | 2.933 s | 2,763 B |
| HUD text size | 17 → 20 | 6.362 s | 2,762 B |
| Finish flash | 2 → 0.75 s | 2.941 s | 2,765 B |

The first reads began within 9 ms of each other. The last build finished **6.365 s** after the earliest read. Each agent received one short task on a preassigned script and returned a targeted substitution. A harness used the MCP JavaScript SDK over stdio to read it, reconnect, check the proposed change against the task, apply it, reread the file and run the verified build. Each output contained nine instances across seven classes. [Exact edits and intervals](agent-live.json).

This is a single demonstration including agent response and tool scheduling time. It excludes model startup, workspace creation, the initial connection, integration and playtesting. No sequential AI baseline was recorded. No model RAM, maximum number of agents or AI speedup can be inferred from this run. The [film](../film) shows the edits in sequence and reports the measured times.

## Scripted load test

![Jump Lab throughput and peak RAM](../docs/media/agent-results.svg)

All 4,800 measured cycles finished successfully. Each cycle read a script over MCP, toggled a Luau value between 8 and 16, verified the edited bytes, rebuilt the place with Rojo, ran a structural check and verified the output file. Warm servers and isolated project directories were used. Workers synchronized before each wave. A single driver coordinated the runs.

- **BloodStudio** runs the native Blood checker with `--classes` and compares its counts against the file header.
- **Rustudio** runs `--stats`, which also loads the document. These checks cover different work. Both run behind the same Node server.
- **Portable** runs the kit’s in-process JavaScript RBXL reader. It was measured in a separate pass and avoids launching a native checker.

| Workers | Checker | Cycles/s | Median ms | p95 ms | Idle MiB | Peak MiB |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | BloodStudio | 69.44 | 13.56 | 20.37 | 57.73 | 163.09 |
| 1 | Rustudio | 34.29 | 27.09 | 42.49 | 59.29 | 165.28 |
| 1 | Portable | 91.33 | 10.70 | 12.82 | 57.62 | 94.12 |
| 2 | BloodStudio | 159.33 | 12.24 | 14.04 | 117.07 | 217.04 |
| 2 | Rustudio | 75.01 | 25.56 | 31.63 | 116.26 | 218.03 |
| 2 | Portable | 168.28 | 11.06 | 15.72 | 116.78 | 206.49 |
| 4 | BloodStudio | 265.22 | 13.85 | 17.35 | 234.44 | 369.64 |
| 4 | Rustudio | 88.16 | 38.66 | 65.37 | 233.65 | 417.55 |
| 4 | Portable | 257.14 | 14.47 | 17.71 | 233.66 | 345.23 |
| 8 | BloodStudio | 439.23 | 16.55 | 20.89 | 467.13 | 683.70 |
| 8 | Rustudio | 152.56 | 46.02 | 62.69 | 465.91 | 798.14 |
| 8 | Portable | 362.01 | 19.95 | 25.12 | 464.14 | 682.26 |
| 16 | BloodStudio | 398.22 | 32.42 | 41.57 | 936.67 | 1316.07 |
| 16 | Rustudio | 181.58 | 76.56 | 92.35 | 933.94 | 1460.74 |
| 16 | Portable | 327.80 | 38.96 | 57.34 | 930.95 | 1313.15 |

At eight workers, BloodStudio reached **2.88×** the Rustudio workflow throughput and used **14.3% less sampled peak RSS**. Compared with one BloodStudio worker, eight achieved **6.33×** the throughput. Going from eight to sixteen reduced throughput by 9.3% and increased peak RSS by 92.5%. Sixteen concurrent workers completed the test. The maximum possible concurrency is unknown.

## What the numbers cover

- Linux x86-64, Intel Core i9-9900K (8 cores, 16 threads), about 31 GiB system memory. Node 26.13.1, MCP 2025-06-18, BloodStudio Agents 0.3.0, Rojo 7.7.1, Blood 0.0.26, installed Rustudio 0.11.3. The installed binary differs from the upstream source revision used for the isolated Rust kernels.
- 320 cycles per setting, one warmup per worker. Throughput divides successful cycles by wall time including synchronization. Latency includes each cycle’s file checks. The median and nearest-rank p95 describe successful cycles. These are short, single runs. Machine load, project size and filesystem caches can change the ranking.
- The driver samples Linux RSS roughly every 5 ms, summing the MCP servers and observed child processes. Shared pages may be counted repeatedly. Fast peaks may be missed. The reported idle value is sampled after warmup. The figures exclude the driver, browser, model, AI client, GPU and play sessions. A memory budget divided by per-worker RSS would be an unreliable agent limit.
- **Roblox Studio** has no equivalent measurement here. The [Windows kit](../tools/windows) measures application startup separately. A matched comparison would require the same changes, verification criteria and host. No Roblox Studio speed or RAM multiplier is claimed.

## Reproduce the load test

Use the full source checkout on Linux with Node 24+, a native Rojo executable first on PATH, mkfifo and getconf. Build the [native engine](../README.md) first. Set the paths for your own installation. Use fresh output filenames.

```sh
export RUSTUDIO_API_DUMP=/absolute/path/to/api-dump.json
node tools/agent_bench.mjs --engine ./build/bloodstudio --rustudio /absolute/path/to/rustudio --cycles 320 --output build/native-run.json
node tools/agent_bench.mjs --portable --cycles 320 --output build/portable-run.json
```

[Native measurements](agent-linux.json) · [Portable measurements](agent-portable.json) · [Driver](../tools/agent_bench.mjs) · [Chart generator](../tools/outils/chart.blood)

To regenerate the figure from the committed reports, run `build/bloodstudio-outils graphique`. For a live trial, use the three tasks in the [agent guide](../docs/AGENTS.md) with your own clients. Report model and inference settings if comparing clients.
