# Reopen a BloodStudio export

The function `import_scene.load(data: [u8]) -> scene.Scene fails { Invalid }` accepts only the exact UTF-8 bytes emitted by `scene.Scene.rbxlx()`. It returns a new scene or `Invalid { offset, reason }`, with a zero-based byte position. The caller must clear the construction history before accepting editor commands. On failure, keep the current scene unchanged.

1. Check the 8 MiB input budget, XML structure and instance counts with `xml_stats.scan`.
2. Decode a single Workspace and its direct, anchored Part, SpawnLocation and Seat children with any orientation and shape using the XML token scanner. Each ID must increase and stay within 1–8,192. The importer reconstructs missing lower IDs by creating and deleting placeholders through the model API.
3. Re-export and compare every byte. Reject any unsupported class, rotation, property, attribute, extra precision or formatting. No unknown data is silently discarded. Even equivalent XML with different whitespace or quote style fails this check.

Selection, undo history and the IDs of deleted trailing Parts are absent from this format. A reopened document allocates new IDs from the highest saved ID plus one. Empty documents start at 1.

The loader performs no I/O. Its manifest grants the filesystem and standard stream capabilities declared by the existing `xml_stats` dependency, which also includes a CLI. The loader calls only the pure scan function.

From the studio workspace, run `blood test import_scene` and `blood test import_scene --engine native --release`. The tests cover lossless names and transforms, sparse IDs, continued editing and explicit rejection of unsupported or malformed documents.

## Roblox object classes

The class comes from the XML Item. The reader requires Anchored=true on every object, Enabled=true and Neutral=true on a SpawnLocation, and Disabled=false on a Seat. Property spelling, order and values are fixed. A disabled or team-specific spawn, a VehicleSeat, an arbitrary saved Studio file or additional properties fall outside the editable profile. Save copies separately. Re-saving in Roblox Studio can introduce properties the strict reader rejects.

## Part colors

An explicit RGB color is written after the boolean properties as an opaque packed decimal `Color3uint8`, matching the [Rustudio fixture](https://github.com/rustudio-org/rustudio/blob/a00f0eb849499ad604bdab700d1cd259e004e2df/checks/ui-blur/strengths.rbxlx). A Part without a color keeps the original schema. The model accepts `Scene.paint(0x0d69ac)` and serializes that color as `4279069100`. The loader rejects altered high bytes and noncanonical formatting.

From the repository root, run `python3 studio/import_scene/verify_color.py build/bloodstudio --rustudio "$(command -v rustudio)"` to check a synthetic colored Part. Blood edits a copy and Rustudio runs a server-side Luau check on its position and RGB channels. This requires an installed Rustudio with headless Play. Missing avatar content can produce warnings. The test only checks scene interoperability.

## Desktop document and Main script

The native editor calls `open_document(data)`. It returns a `Document` with `parts` and UTF-8 `script` fields, cleared selection and empty edit history. An empty script preserves the existing Workspace-only XML. A nonempty one adds a single ServerScriptService with a Script named Main. The two fixed referents RBX8193 and RBX8194 are outside the range reserved for Parts. The source is escaped as XML text inside a ProtectedString, including carriage returns. Opening a document does not run its scripts.

Use `Document.checked_xml()` before writing a copy. It reopens the encoded bytes and refuses unsupported data, invalid XML controls and documents over 8 MiB. The existing `load` API used by the scene CLI continues to reject files containing scripts, so it cannot silently drop source. Multiple scripts, other services, nested Parts and arbitrary Roblox files remain unsupported.

Run the following on an exported synthetic desktop sample with a nonempty Main script.

```sh
python3 studio/import_scene/verify_document.py sample.rbxlx --rustudio "$(command -v rustudio)"
```

The check reads the expected Part count and source from XML. It runs Rustudio on a temporary copy with isolated settings, compares the class counts from `--stats` and verifies that `--dump-scripts` returns the exact UTF-8 bytes for Main. It does not start Play or evaluate Luau.


## Orientation

Four canonical Y-axis rotation matrices are kept as quarters. Any other matrix gives an angle to a thousandth of a degree, and the file is refused unless that angle writes the same bytes again. Transparency, Material and shape are read too. The XML stores local size. The inspector and collision controller use the world extents, exchanging X and Z on odd quarter turns. Rotation preserves the centre, colour and local dimensions. The old identity matrix remains byte-compatible.
