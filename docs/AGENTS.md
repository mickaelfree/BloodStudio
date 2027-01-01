# Build a Roblox place with your AI client

**[Download the Agents kit](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Agents.zip)** · [Source](https://github.com/mickaelfree/BloodStudio/tree/main/agents) · [Français](https://github.com/mickaelfree/BloodStudio/blob/main/docs/DEMARRAGE.md) · [Measurements](https://github.com/mickaelfree/BloodStudio/blob/main/results/AGENTS.md)

BloodStudio gives an agent a local copy of a Rojo project, access to its Luau source and a way to build a place. Bring your own AI client. No model or API credentials are bundled. Creating a copy starts no AI and costs no model tokens.

## Try the offline sample

Open the saved [BloodStudio.html](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio.html) file in a browser to edit Jump Lab and export RBXLX without Node.js. This standalone edition uses browser storage when available. It has no access to the project folders or MCP clients on your machine. Use the kit below for those. Rebuild the offline file from a full source checkout with `node tools/offline_editor.mjs`.

## Start without typing commands

Install [Node.js 24 or newer](https://nodejs.org/en/download) for the editor and [Rojo 7](https://github.com/rojo-rbx/rojo/releases/tag/v7.7.1) for builds. Make sure both programs are on your PATH. Extract the entire ZIP into a writable folder. Open the appropriate launcher and keep its window open while you edit.

| System | Double-click | Status |
| --- | --- | --- |
| Linux | `BloodStudio-Agents.desktop` | CLI, MCP, builds and editor logic tested on x86-64. Desktop environments vary in launcher support. |
| Windows | `BloodStudio-Agents.cmd` | Launcher provided. Native test pending. |
| macOS | `BloodStudio-Agents.command` | Launcher provided. Native test pending. |

The browser editor uses a temporary loopback address. Keep the address private. Close the launcher or press Ctrl+C in it to stop the server. These scripts are unsigned. Follow the software policy of your device.

By default the launcher opens the bundled [Jump Lab](../examples/JumpLab). For another game, create a plain file named `project.txt` next to the launchers. Paste the absolute path to the project's `.project.json` file on one line, without quotes, and reopen the launcher. Remove that line to return to Jump Lab. Windows also accepts a project file dropped onto the launcher. The optional CLI uses `--project` directly.

## Give each agent a task

1. Choose **New agent copy**. Enter `jump`, select that copy, then choose **CLI & MCP → Copy JSON**.
2. Merge that server entry into your MCP client's local configuration. The output includes absolute paths. If the client uses a different config format, copy the command and arguments into its stdio fields. Use one client session per copy. Give servers unique names if you combine entries.
3. Ask the agent to make the change below. Watch **Activity**, reload the file if it changed and review the result. The editor sees disk changes on refresh or roughly every six seconds.
4. Repeat for `hud` and `finish` to try the other assignments. Review each diff, bring the edits you want back to the main project and build again. Each result is a separate place. There is no automatic merge.

> In this copy, use list_scripts and read_script to find the jump setting. Change the jump height from 8 to 16 studs with edit_script. Read it again, run build_place and report the output path and verification result. Leave all other files unchanged.

| Copy | Script | Task |
| --- | --- | --- |
| jump | Jump.server.luau | Raise the jump from 8 to 16 studs |
| hud | TrailGuide.client.luau | Increase the label text size from 17 to 20 |
| finish | Victory.server.luau | Shorten the flash from 2 seconds to 0.75 seconds |

Prefer editing directly? Select a script, save with Ctrl/Cmd+S and choose **Build place**. Review `build/BloodStudio.rbxl` in the selected folder and playtest separately in Roblox Studio. The build checks file structure. It cannot verify that a jump feels right or that the game runs correctly.

## Use the same tools in a terminal

From the extracted folder, use a fresh copy ID for each attempt.

```sh
node agents/bloodstudio.mjs fork scout
node agents/bloodstudio.mjs list --workspace scout
node agents/bloodstudio.mjs read Jump.server.luau --workspace scout
node agents/bloodstudio.mjs edit Jump.server.luau --find "JUMP_HEIGHT = 8" --replace "JUMP_HEIGHT = 16" --workspace scout
node agents/bloodstudio.mjs build --workspace scout
node agents/bloodstudio.mjs playtest --workspace scout
node agents/bloodstudio.mjs config --workspace scout
```

Append `--project /absolute/path/to/your.project.json` to **every** command for another project. Use `ui` for the browser editor or `config --read-only` for a review session. Supply `--rojo` with an absolute executable path if the client's PATH differs. The portable ZIP includes the Node reader. In a full source checkout, `node tools/build_engine.mjs` compiles the optional native checker with Blood 0.0.29. The full Linux ZIP includes that executable. Select `--portable` to force the Node reader or `--engine` to select a trusted BloodStudio binary. The build reports which verifier ran.

## MCP integration

For whole games, use the Blood server: `build/studio mcp`, described in [studio/mcp/README.md](../studio/mcp/README.md). The Node server below stays for Rojo projects and media tools.

The server speaks [MCP over stdio](https://modelcontextprotocol.io/specification/2025-06-18/basic/transports). A client starts it with `mcp`. Running that command alone waits for JSON-RPC on stdin. The config below is illustrative. Generate your actual paths with `config` after creating the copy.

```json
{
  "mcpServers": {
    "bloodstudio-jump": {
      "command": "node",
      "args": ["/path/to/agents/bloodstudio.mjs", "mcp", "--project", "/path/to/JumpLab", "--workspace", "jump"]
    }
  }
}
```

An unrestricted session can use `list_workspaces` and `fork_project` and can edit the main project. A session with `--workspace jump` exposes `list_scripts`, `read_script`, `edit_script` and `build_place` for that copy. The native engine can also advertise the read-only `transpile_blood` tool after a successful probe. After a separate `--ui-devices` probe it can advertise `ui_devices`, `ui_check`, `ui_preview` and `ui_export` for [declarative Roblox interfaces](../studio/ui/README.md). It returns Luau for one to eight [Blood functions](../studio/transpile/README.md) without applying or executing the code. Add `--read-only` to remove edits and builds. Edits require a prior read and one exact match. On a conflict, read again and review the new file.

After `sculta-blood --version` succeeds, the server can also advertise mesh tools: `sculta_eval`, `sculta_check`, `sculta_weights` and `blender_status` in read-only sessions, plus `sculta_import`, `sculta_rig`, `sculta_animate` and `blender_mesh` when writes are allowed. `--portable` omits those mesh tools. Add `--read-only` to remove edits and builds. Edits require a prior read and one exact match. On a conflict, read again and review the new file.

The same mesh operations are available from the Agents CLI, for example `node agents/bloodstudio.mjs mesh eval < model.sculta`. Mesh paths must stay inside the selected project.

When `bloodstudio-audio` is present, the same server advertises `audio_presets`, `audio_sfx`, `audio_music`, `audio_edit`, `audio_layer`, `audio_loudness`, `audio_export` and `audio_ai`.

## Boundaries

- Use trusted local projects and executables. A client with separate shell or file privileges may have broader access. Review what your AI provider receives before sharing private source.
- Copies live beside the project as `<project>.bloodstudio-<id>`. The registry is in `.bloodstudio/workspaces.json`. Both require writable folders. Use a new ID if you manually remove a copy.
- The snapshot covers supported local Rojo references and `rokit.toml`. Hidden files, links, parent traversal and external project paths are unsupported. Limits include 2 MiB per script, 25,000 entries and 256 MiB for copied inputs or the place. No arbitrary shell or publish tool is exposed.
- A build uses a temporary snapshot. Review externally changed output before rebuilding. If a process is killed, first ensure no writer is running before removing an empty stale `.bloodstudio/write.lock` directory in that workspace.
