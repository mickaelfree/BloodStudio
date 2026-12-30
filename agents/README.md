# BloodStudio Agents

[Start with Jump Lab](../docs/AGENTS.md) · [MCP protocol](protocol.mjs) · [Project operations](workspace.mjs) · [Browser UI](ui.mjs) · [CLI](bloodstudio.mjs)

The Linux desktop build also supports [render_photo](../docs/PHOTO.md) in isolated workspaces. By default the MCP response contains file metadata. Start a scoped client with `--photo-preview` and request `preview: true` to include a reduced PNG. The tool has no upload operation.

Give each agent its own Rojo working copy. Review the changes in Luau, build locally and playtest the resulting place before publishing.

## Translate Blood into Luau over MCP

The local stdio server offers `transpile_blood` when the selected native BloodStudio CLI passes a translation probe at initialization. Reconnect after rebuilding the CLI. The portable kit works without this tool. The tool is hidden with `--portable`, `--rustudio`, a missing executable or an older checker.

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
