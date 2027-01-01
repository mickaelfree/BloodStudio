# Compare two isolated copies

**[Blood Photo](PHOTO.md)** can prepare thumbnails in a new copy’s build/photos directory. The scope is a single copy. Only enable the preview checkbox before copying the configuration if that client may receive images. Reconnect after changing the setting. The existing session keeps its permissions.

Open **Plugins → Agents** or the MCP chip in the native Linux build. The dialog uses the existing local Node workspace bridge and a Rojo executable for building. Blood supplies the six briefs. No AI account, paid request or external client starts when the dialog opens.

1. Choose a local Rojo project or **Jump Lab**. Create a fresh ID for each task. The host writes a sibling copy and a registration in the original project's local .bloodstudio directory.
2. Select a role, expand **Mission brief** and copy the prompt. Connect your client with **Copy MCP JSON**. Repeat with a different ID for each client. The role text is guidance. It does not set permissions. Use the existing --read-only server option when a client must be unable to edit.
3. Choose **Load copies**, select different IDs for A and B, then **Compare**. The report shows the first differing lines for each changed script or declared draft against today's source. Two different edits to the same file are marked as a conflict. An older copy can lack a recorded base. The report warns if the source has moved. Its output is capped at 64 KiB.
4. **Build A** or **Build B** compiles only the selected directory. The host compares the input revisions again before and after Rojo. A stale selection must be reviewed again. A build may already exist on disk if another input changed while Rojo was running. **Inspect build** opens the verified path in the read-only dock. No merge or remote publication takes place.

To include a Blood draft in new copies, place a file named bloodstudio.drafts.json next to the project manifest. Include only explicitly intended relative paths.

~~~json
{"drafts":["src/rules.blood"]}
~~~

The optional list accepts up to 64 UTF-8 files of at most 8,192 bytes each. A changed list requires new copies. Drafts are excluded from Rojo builds and the script editing tools. Translation accepts the supplied source text in memory. The host can review at most 4,096 scripts and drafts totaling 16 MiB per column. Source changes are checked against the current files. No historical text or complete line-by-line diff is kept.

The comparison command is local to the host. It is intentionally unavailable through MCP.

~~~sh
node agents/compare.mjs "$PWD/examples/JumpLab/JumpLab.project.json" scout builder
~~~

## Animated preview utility

The optional Blood 0.0.29 tool combines full frames at 20 fps without re-encoding the pixel data. Use trusted PNG captures with the same dimensions, 8-bit RGB or RGBA, no interlacing. It checks framing and CRCs and discards ancillary metadata. It does not decode or validate compressed pixels. Write to a new filename and discard incomplete output on error.

~~~sh
cd studio
blood build --release apng.main --opt 3 -o ../build/film
cd ..
set -C
build/film frame001.png frame002.png frame003.png > preview.png
~~~
