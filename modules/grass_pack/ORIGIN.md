# Grass blade packing

The Rust kernel and test come from the [rustudio contributors](https://github.com/rustudio-org/rustudio) under GPL-3.0-only. The upstream revision is [a00f0eb849499ad604bdab700d1cd259e004e2df](https://github.com/rustudio-org/rustudio/commit/a00f0eb849499ad604bdab700d1cd259e004e2df).

| Upstream source | SHA-256 before adaptation |
| --- | --- |
| [crates/rustudio-core/src/grass_pack.rs](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/crates/rustudio-core/src/grass_pack.rs) | `5ac42d6bd2d9f18ec8f56d809c2019c33d8f9356eb7de50ae908432055810cc6` |
| [tests/fixtures/grass/quantization.bin](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/tests/fixtures/grass/quantization.bin) | `e9d3a9a5c45326b4385398656b7830d33ce44cbd3f8d1afbc0ca3c8fe14a5434` |

On 2026-12-30, the Rust test was changed to read the same data from `quantization.hex` using the harness. The Rust kernel is unchanged. The Blood version is a translation. The two drivers are new. All files here use GPL-3.0-only.

Run both executables from this directory. Without arguments, each checks the exact float bits of all 1,536 components against the 128 upstream records, then prints a checksum. The input file encodes eleven little-endian float32 inputs and twelve signed 16-bit expected outputs per record. Each input record is 68 bytes. The expected outputs are scaled by 1/512.

With `bench`, both drivers process 4,194,304 blades. They cycle through the real inputs, increasing the position offset by 1/512 after each group of 128. This exercises the signed low-word wrap. Each run includes process startup, decoding the fixture once, and a rolling checksum over every component. Compare elapsed times only after both checksum files match. This measures a CPU kernel together with its driver. It does not measure rendered frame rate or editor latency.
