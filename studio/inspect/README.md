# Roblox binary inspector

This module reads the outer structure shared by binary RBXL places and RBXM models. It emits JSON without running Luau, loading the instance tree or decompressing any chunk.

## Build and run

From the repository root, build the CLI and run these checks.

```sh
make studio
python3 studio/inspect/check_cli.py build/bloodstudio
build/bloodstudio --inspect example.rbxl
build/bloodstudio --classes example.rbxl
```

The `--inspect` mode walks chunks. The separate [class decoder](CLASSES.md) handles `--classes`.

The program takes one file. Exit status 0 means the outer structure passed, 1 indicates an I/O or format error, and 2 means invalid arguments. On success, stdout contains one JSON object. The CLI accepts regular files up to 256 MiB and follows symlinks. The parser accepts up to 65,536 chunks including the terminal chunk. Both limits are local resource policies.

## What the report means

- `classes` and `instances` are the two unsigned counters declared by the header. The parser never uses those counts for allocation.
- `offset` points to the chunk's 16-byte header. `stored_bytes` is the payload length on disk. `uncompressed_bytes` is the size declared for the decoded data.
- `compression_hint` follows the reference reader's choice of decoder. A zero compressed length means raw bytes. Otherwise the Zstandard magic selects Zstandard, and other payloads are labelled LZ4. Only the framing has been verified.
- `name` shows printable tags and displays the NUL-terminated end tag as `END`. Other binary tags appear as `?`. The unsigned little-endian `tag_le` always preserves all four bytes.
- As in Rustudio, parsing stops at the first complete `END\0` chunk and accepts its payload without checking the closing text. `trailing_bytes` counts any remaining data.

The reader checks the magic, signature, version 0, reserved fields, header and payload bounds and the presence of the end marker. It does not distinguish an RBXL from an RBXM, check payload semantics, reconcile header counts, read XML, or support saving. The CLI reads the bounded file into memory before scanning it.

## Reproduce the fixture checks

The optional second argument to the Python test selects an existing checkout of [Rojo's test files](https://github.com/rojo-rbx/rbx-test-files/tree/59479fdb7ab62996ab5510060329346f6ccee61f). The script checks the SHA-256 of each input, then compares every JSON field with an independent Python framing reader. No fixture files are bundled.

```sh
out=$(mktemp -d)
git clone https://github.com/rojo-rbx/rbx-test-files.git "$out/fixtures"
git -C "$out/fixtures" checkout --detach 59479fdb7ab62996ab5510060329346f6ccee61f
python3 studio/inspect/check_cli.py build/bloodstudio "$out/fixtures"
python3 studio/inspect/check_classes.py "$out/fixtures" build/bloodstudio --classes
```

| Upstream fixture | Classes | Instances | Chunks including END |
| --- | ---: | ---: | ---: |
| default-inserted-folder | 1 | 1 | 7 |
| three-nested-folders | 1 | 3 | 7 |
| baseplate-413 | 42 | 47 | 370 |
| baseplate-566 | 60 | 60 | 796 |

## Format sources

The parser was written in Blood using the layout in [Rustudio's vendored rbx_binary 3.0.1](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df/vendor/rbx_binary/src), in particular `core.rs`, `deserializer/header.rs`, `chunk.rs`, `deserializer/mod.rs` and `deserializer/state.rs`. Compare the [upstream Rojo implementation](https://github.com/rojo-rbx/rbx-dom/tree/1dc23ee7d9c29fe68a0860389c0ee2a4daef4037/rbx_binary/src). The upstream MIT notice is preserved in [LICENSE-rbx_binary.txt](LICENSE-rbx_binary.txt).
