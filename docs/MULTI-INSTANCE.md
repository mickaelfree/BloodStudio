# Two native windows and two MCP sessions

Linux x86-64, 30 December 2026. Each row is a separate workload. The two clients used scripted MCP calls. No model inference, public place, live Roblox connection or user project was involved.

| Workload | Runs | Median peak PSS | Median peak RSS |
| --- | ---: | ---: | ---: |
| [Two native windows together](../results/dual-preview-linux.json) | 3 | 109.97 MiB | 179.08 MiB |
| [Two MCP sessions together](../results/dual-mcp-linux.json) | 7 | 115.81 MiB | 171.54 MiB |
| [One native Fusion sequence](../results/fusion-dock-edit-linux.json) | 3 | 74.79 MiB | 109.61 MiB |
| [One Fusion sequence with software MP4 rendering](../results/fusion-dock-render-linux.json) | 3 | 628.00 MiB | 733.08 MiB |

## Native windows

Two separate native GTK processes opened different local binary variants of an original 486-Part naval scene for read-only inspection. Each used its own home, cache and test Wayland display. The test checked that both processes were observed together, buffers were committed, captures were distinct and input digests were unchanged. The measurement covers concurrent capture, excludes the display wrappers, and includes the new viewport framing. No game simulation was running. The three recorded runs followed one discarded warmup.

To exercise another pair of trusted, synthetic fixtures, name them Brise-Lame-Assaut.rbxl and Brise-Lame-Tempete.rbxl in a private folder. Use two visibly distinct scenes. Build the [native Linux editor](DESKTOP.md) and run from the repository root.

~~~sh
cc -std=c17 -O2 tests/wayland_test.c -o build/test-display
python3 -B tools/measure_two_previews.py --studio . --variants /path/to/fixtures
~~~

The files used for the table are identified by their hashes in the JSON. Different inputs will give different results. The harness requires valid places and has no script execution step.

## Agent sessions

Each trial created two separate copies of the same synthetic Rojo project and initialized two scoped stdio servers. A request specifying the sibling workspace was refused. In parallel, each scripted client prepared a Blood draft, translated it through the read-only tool, edited the Luau module and HUD, built a place with Rojo 7.7.1, checked its structure with BloodStudio and reread the scripts. A driver outside MCP stored the draft within each copy. No changes were allowed to the input.

One warmup was excluded. The paired median was **118.781 ms** across seven trials, with 95.500–138.834 ms observed. The timer excludes launch, copy creation, the independent decoder and the subsequent Rustudio replays. After timing, each output was decoded and run offline in Rustudio 0.11.3. Identical inputs at 1.2, 3.6 and 6.0 seconds produced either 0 hull and 180 coins, or 60 hull and no coins. All 14 outputs passed. The reference source target remains Rustudio 0.11.5. The CLI and MCP tools used the 33d58e8 sources, unchanged by the viewport work.

## Limits

All memory values are medians of sampled peaks. Linux PSS divides shared pages among processes. RSS can count a shared page more than once. Sampling misses brief spikes. No GPU allocations or external model processes are included. The separate [Fusion](FUSION.md) measurements use the parent binary from 33d58e8, a smaller 36-Part scene and a GTK script with built-in waits. The MP4 workload includes a separate Bloodshot renderer and encoder. Do not sum these rows, extrapolate an agent limit or infer a speedup over another editor. A matched comparison would need identical input, successful changes and editor behavior on the same host.
