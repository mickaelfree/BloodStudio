# Fixed simulation clock

This package ports the 60 Hz simulation accumulator, seeking, time conversion and callback scheduling from Rustudio. It exposes the eight methods on `FixedSim` plus a zero-state constructor. It runs in isolation. No physics, Lua callbacks, rendering, editor UI or network synchronization occurs in the benchmark.

## Source and changes

Rustudio contributors, GPL-3.0-only as specified in the upstream [workspace](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/Cargo.toml). See the repository license.

- [fixed_sim.rs](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/fixed_sim.rs) is included byte-for-byte in `rust/fixed_sim.rs`, Git blob `3aedbef51e098d41c08a2fb2bef5798a8e96b50a`.
- On 2026-12-30, the three simulation constants in [mech.rs](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/mech.rs#L517-L519) were extracted into `rust/mech.rs` with a provenance header. The two drivers are new.
- The Blood translation in `blood/fixed_sim.blood` preserves the 1 ns tolerance, four-step hitch cap and fractional carry. The clock computes the time in single precision before widening. The frame counter wraps explicitly to match optimized Rust. The Blood tests translate and extend upstream coverage.

## Check the standalone programs

From this directory, with Rust and Blood 0.0.26 plus its matching standard library on the host, run the following in a POSIX shell.

```sh
set -eu
build=$(mktemp -d)
test "$(git hash-object rust/fixed_sim.rs)" = 3aedbef51e098d41c08a2fb2bef5798a8e96b50a
rustc --edition 2021 --test rust/main.rs -o "$build/tests"
"$build/tests"
rustc --edition 2021 -C opt-level=3 rust/main.rs -o "$build/reference"
(cd blood && blood check && blood test && blood test --engine native --release && blood build fixed_sim.main --opt 3 -o "$build/port")
for exe in reference port
do
    "$build/$exe" > "$build/$exe.trace"
    cmp expected.txt "$build/$exe.trace"
    "$build/$exe" bench > "$build/$exe.bench"
    cmp bench.txt "$build/$exe.bench"
done
```

The no-argument trace covers six frame rates, negative deltas, pauses, scaled time, hitches, reset, all six callback frequencies, two unknown frequencies, and 4,096 mixed updates. Times are printed as the decimal value of their IEEE 754 bit patterns for exact comparison.

The `bench` argument runs 10,000,000 deterministic updates with varying frame durations, occasional hitches, changing rates and one callback eligibility check per update. Each program prints the workload count, final frame, eligible count, weighted frame checksum and time bits. Timing the process includes input generation, observation and process startup. A comparison is meaningful only after both programs pass the same output checks.

## Initial verification

On 2026-12-30, the original four Rust tests passed with rustc 1.99.0 on x86_64 Linux. All seven [Blood 0.0.26](https://github.com/anomalyco/blood/releases/tag/v0.0.26) tests passed both in the default engine and in native release mode. The optimized Blood executable matched both Rust traces byte for byte, including the 10,000,000-update checksum.

Blood warned that the host Clang 23.1.5 has a known loop vectorization issue at optimization levels 2 and 3. Recheck on Clang 23.1.8 or newer before generalizing performance claims. The output checks cover these workloads only.
