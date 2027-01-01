# CPU measurements · 30 December 2026

These runs compare two Rustudio algorithms and their complete standalone drivers. They measure wall time per fresh process, including startup, deterministic input generation or fixture decoding, checksum and shutdown. Timing excludes compilation. They do not measure throughput of a running editor.

| Series | Fixed clock Rust / Blood | Grass packing Rust / Blood |
| --- | ---: | ---: |
| [Rust release](linux-x86_64-release.json) | 134.39 / 126.04 ms | 102.98 / 65.25 ms |
| [Rust release, repeat](linux-x86_64-repeat.json) | 121.95 / 113.63 ms | 102.34 / 65.05 ms |
| [Checked Rust arithmetic](linux-x86_64.json) | 156.74 / 115.76 ms | 104.84 / 69.02 ms |

The main table pools the 60 samples per language from the two release series, then computes 100 × (median Blood / median Rust − 1). The individual release series show 6.2% and 6.8% less time for the fixed clock. Combining their raw samples gives 5.7%. Blood finished first in 48 of the 60 pairs. System load varied, particularly in the first series. The grass measurements were more consistent, with Blood first in 60 of 60 pairs. Neither comparison establishes a general language advantage.

## Reproduction

- Linux x86-64, Intel Core i9-9900K, both processes pinned to logical CPU 5 during measurement. Frequency was not locked. The host was shared.
- Rust 1.99.0, single-file drivers compiled with edition 2021, optimization level 3 and native CPU tuning. The checked series adds `-C overflow-checks=yes` to match Blood's default checks for integer arithmetic. The Rust workspace has no such override on ordinary release builds.
- Blood 0.0.26, `--release --opt 3`, `BLOOD_CPU=native`, Clang 22.1.8. The local default Clang 23.1.5 triggered an optimizer warning from Blood. All recorded cross-language samples used 22.1.8.
- Each series uses four untimed warm-up pairs then 30 timed pairs per workload. Execution order reverses on every pair. Every invocation must exit successfully and match the reference bytes. All samples are retained. The JSON includes median absolute deviation, nearest-rank p95 and the median of the paired Rust/Blood ratios.
- The [fixed clock](../modules/fixed_sim/README.md) exercises pauses, hitches and scaled time. The [grass kernel](../modules/grass_pack/ORIGIN.md) checks 1,536 stored components, then cycles through the 128 input records while shifting the base position. Benchmark outputs are checksums. Unit tests check individual values.

```sh
# Substitute an allowed logical CPU, or omit taskset.
(cd tools/mesure && taskset -c 5 blood run --release -- --rust-release --warmups 4 --pairs 30 --output ../../build/release.json)
(cd tools/mesure && taskset -c 5 blood run --release -- --rust-release --warmups 4 --pairs 30 --output ../../build/repeat.json)
(cd tools/mesure && taskset -c 5 blood run --release -- --warmups 4 --pairs 30 --output ../../build/checked.json)
```

## Loading real exports in Rustudio

The [installed Rustudio binary](rustudio-load.json) opened generated grids of 3, 300 and 3,000 anchored parts using `--stats`. The process reported the expected Part and Workspace counts each time. Median wall times including startup were 11.10, 19.71 and 86.06 ms over ten runs after two warm-ups. The file records the binary and input digests. The exact build revision of that installed binary was unavailable. The two kernel benchmarks use the pinned Rust source directly.

BloodStudio's structural count does less work than Rustudio's document import, which constructs additional services. This baseline deliberately has no cross-application speed ratio. To repeat with an installed Rustudio binary, run `make studio` and supply paths to its actual executable and API dump.

```sh
python3 tools/rustudio_baseline.py /path/to/rustudio --api /path/to/api-dump.json
```
