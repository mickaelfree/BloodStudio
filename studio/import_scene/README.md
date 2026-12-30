# Reopen a BloodStudio export

The function `import_scene.load(data: [u8]) -> scene.Scene fails { Invalid }` accepts only the exact UTF-8 bytes emitted by `scene.Scene.rbxlx()`. It returns a new scene or `Invalid { offset, reason }`, with a zero-based byte position. The caller must clear the construction history before accepting editor commands. On failure, keep the current scene unchanged.

1. Check the 8 MiB input budget, XML structure and instance counts with `xml_stats.scan`.
2. Decode a single Workspace and its direct, anchored, axis-aligned Parts using the XML token scanner. Each ID must increase and stay within 1–8,192. The importer reconstructs missing lower IDs by creating and deleting placeholders through the model API.
3. Re-export and compare every byte. Reject any unsupported class, rotation, property, attribute, extra precision or formatting. No unknown data is silently discarded. Even equivalent XML with different whitespace or quote style fails this check.

Selection, undo history and the IDs of deleted trailing Parts are absent from this format. A reopened document allocates new IDs from the highest saved ID plus one. Empty documents start at 1.

The loader performs no I/O. Its manifest grants the filesystem and standard stream capabilities declared by the existing `xml_stats` dependency, which also includes a CLI. The loader calls only the pure scan function.

From the studio workspace, run `blood test import_scene` and `blood test import_scene --engine native --release`. The tests cover lossless names and transforms, sparse IDs, continued editing and explicit rejection of unsupported or malformed documents.
