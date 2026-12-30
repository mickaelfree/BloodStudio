# Reading binary class counts

The Blood function `inspect.classes(data)` returns a JSON string. `inspect.class_report(data)` returns the same information as a typed value. Each entry describes one INST type ID in file order. Repeated names with different IDs remain separate. The instance total is the sum of the per-type counters.

```json
{"classes":1,"instances":3,"types":[{"id":0,"name":"Folder","instances":3,"service":false}]}
```

The scanner first checks the outer framing, then decodes only INST payloads. It accepts raw bytes, raw LZ4 blocks and Zstandard streams supported by Blood. The decoder must produce exactly the declared length. Object formats 0 and 1 are supported. Each entry must supply a UTF-8 class name, four bytes per interleaved referent, and one additional marker byte per instance when the service flag is set. Type IDs must be unique. The parser rejects totals that disagree with the file header.

This inspect mode checks referent and marker **lengths**. It does not interpret their values, detect duplicate referents, resolve the class schema, or load properties and parent links. The strict layout and header checks can reject unusual files that more permissive readers accept. Diagnostics for compressed chunks point to the start of the stored payload.

## Resource limits

The framing reader's file and chunk limits still apply. The following additional limits are local policy.

| Resource | Limit |
| --- | ---: |
| INST records | 4,096 |
| Class name, UTF-8 | 1–1,024 bytes |
| Stored bytes per INST | 16 MiB |
| Decoded bytes per INST | 8 MiB |
| Decoded INST bytes per file | 64 MiB |

The scanner accumulates actual records, independent of declared header counts. Bounded decoders process one compressed record at a time. The per-file budget counts raw INST payloads too.

## Validation

The seven additional Blood tests cover mixed codecs, duplicate IDs, header mismatches, truncated fields, unsupported formats, malformed encodings, both decoded-length mismatch directions, and empty input. Run `blood test --release` from the studio workspace.

A separate check used Python's little-endian struct reader and the system `liblz4` raw block decoder on the four [Rojo fixtures](https://github.com/rojo-rbx/rbx-test-files/tree/59479fdb7ab62996ab5510060329346f6ccee61f) listed in the inspector README. All type IDs, names, flags and instance counts matched. These fixtures exercise LZ4. Zstandard coverage uses generated test data.

| Fixture | Types | Service types | Instances |
| --- | ---: | ---: | ---: |
| default-inserted-folder | 1 | 0 | 1 |
| three-nested-folders | 1 | 0 | 3 |
| baseplate-413 | 42 | 37 | 47 |
| baseplate-566 | 60 | 46 | 60 |

## Sources

The layout follows the [Rustudio reader](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/vendor/rbx_binary/src/deserializer/state.rs) and [serializer](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/vendor/rbx_binary/src/serializer/state.rs). The decoder uses [Blood's LZ4 package](../vendor/lz4/README.md) and [Blood's Zstandard library](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/std/compress/zstd) at v0.0.26.
