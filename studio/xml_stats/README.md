# Roblox XML statistics

This Blood component reads one UTF-8 XML place or model. It counts unprefixed `Item` nodes, records the deepest chain of nested instances and emits class counts in sorted order. The first instance has depth 1. An empty `roblox` root has depth 0. No script runs and no external content is fetched.

From the repository root, use Blood 0.0.26 and Python 3.

```sh
make studio
build/bloodstudio --stats studio/xml_stats/fixtures/nested.rbxlx
python3 studio/xml_stats/verify.py build/bloodstudio
```

The example writes one JSON record to stdout.

```json
{"instances":5,"max_depth":3,"classes":{"Folder":1,"Part":2,"Script":1,"Workspace":1}}
```

Missing or extra arguments exit with code 2. File, format and write errors exit with code 1. Input failures print a diagnostic to stderr without partial JSON. The content determines the format, independently of filename extension.

## Scope

- Supports one unprefixed `roblox` root with an optional version attribute equal to 4. Each `Item` requires a nonblank `class` and a parent of `roblox` or `Item`. A stack checks matching tag names. Comments, processing instructions, CDATA and property text never count as instances.
- Reads a regular file into memory up to 64 MiB. The XML scanner consumes 64 KiB chunks and limits individual tokens to 16 MiB. The tree depth limit is 4,096 XML elements including the root. Class names are limited to 256 decoded UTF-8 bytes and 16,384 distinct values.
- Rejects DTDs and unknown entity references. The scanner validates token syntax, UTF-8 and XML characters. The reader does not fully validate XML declarations, namespace bindings, property schemas, class names, referents or Roblox semantics. The XML declaration does not select a different character encoding.
- This is a new reader for the statistics command. It does not handle binary RBXL or RBXM, load an editor document, or claim complete parity with Rustudio's CLI.

## Provenance and checks

The [Blood XML package](https://github.com/anomalyco/blood/tree/5e39bf1df33b6f948a10ad29dc8060682bf0233d/pkg/xml) from v0.0.26 is included in `../vendor/xml` for offline builds. Its production source files, manifest and README are unchanged. The upstream test suite is omitted. See `../vendor/xml/LICENSE` for Anomaly's MIT license. The `xml_stats` application and synthetic examples are original project code under GPL-3.0-only.

On 2026-12-30 all nine first-party tests passed in both default and native release modes. The optimized program also matched Python ElementTree on ten inputs, including a 16,384-instance generated tree, and rejected eleven malformed inputs or invalid invocations. This compares the structural counts to an independent parser. Timing relative to Rustudio remains unmeasured.
