# BloodStudio Agents

[Start with Jump Lab](../docs/AGENTS.md) · [MCP protocol](protocol.mjs) · [Project operations](workspace.mjs) · [Browser UI](ui.mjs) · [CLI](bloodstudio.mjs)

The Linux desktop build also supports [render_photo](../docs/PHOTO.md) in isolated workspaces. By default the MCP response contains file metadata. Start a scoped client with `--photo-preview` and request `preview: true` to include a reduced PNG. The tool has no upload operation.

Give each agent its own Rojo working copy. Review the changes in Luau, build locally and playtest the resulting place before publishing.

## Translate Blood into Luau over MCP

The local stdio server offers `transpile_blood` when the selected native BloodStudio CLI passes a translation probe at initialization. It also offers the `audio_*` tools when `bloodstudio-audio` passes a presets probe. Reconnect after rebuilding the CLI. The portable kit works without this tool. The tool is hidden with `--portable`, `--rustudio`, a missing executable or an older checker.

Send one to eight functions in the [supported Blood gameplay subset](../studio/transpile/README.md), at most 8,192 UTF-8 bytes. For example, these are the arguments for `tools/call`.

```json
{
  "name": "transpile_blood",
  "arguments": {
    "source": "namespace gameplay\npub fn armor(hit: i32) -> i32 { return hit - 5 }"
  }
}
```

The result contains the generated local Luau functions in `structuredContent.luau`. Only the source string goes to the CLI on standard input. The operation has no workspace or path argument, writes no files and runs no gameplay code. It is also available in scoped and read-only sessions. Review the result before any separate edit. Invalid input returns an error without partial code.

## Evaluate and check meshes

When `build/sculta-blood` or `SCULTA_BLOOD` answers `--version`, the same server also offers mesh tools. `--portable` hides them. Read-only sessions keep `sculta_eval`, `sculta_check`, `sculta_weights` and `blender_status`. Writable sessions also get `sculta_import`, `sculta_rig`, `sculta_animate` and `blender_mesh`. Paths stay project-relative. Parent traversal, absolute paths and symbolic links are rejected.

`sculta_eval` takes Sculta source of at most 256 KiB and returns the native JSON observation. Optional `scene` and `preview` strings are `"true"` or `"false"`. The CLI reads that source from standard input:

```sh
node agents/bloodstudio.mjs mesh eval < model.sculta
node agents/bloodstudio.mjs mesh check model.obj
node agents/bloodstudio.mjs mesh blender-status
node agents/bloodstudio.mjs mesh rig biped --out biped.glb
node agents/bloodstudio.mjs mesh weights walker
```

If the current Blood binary has no `import` or `check` command, those tools return a clear error. `blender_mesh` calls `tools/mesh_pipeline.py` and skips when Blender is not installed.
