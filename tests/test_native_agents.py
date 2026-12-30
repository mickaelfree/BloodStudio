# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the GTK MCP dialog only against a fresh copy of the bundled example."""
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PACKAGES = ["gtk4 >= 4.10", "jansson >= 2.10"]
PROGRAM = r'''
#include "agents.c"
static char *opened;
void bs_path(int32_t event, const char *path) {
    g_assert_cmpint(event, ==, 40);
    opened = g_strdup(path);
}

static void wait_for_run(Agents *a) {
    while (!gtk_widget_get_sensitive(a->inputs))
        g_main_context_iteration(NULL, TRUE);
}

int main(int argc, char **argv) {
    (void)argv;
    g_assert_false(scoped_config("{}", "agent-1"));
    g_assert_false(scoped_config("{\"mcpServers\":{\"bloodstudio\":{\"args\":[\"x\",\"mcp\",\"--project\",\"root\"]}}}", "agent-1"));
    gtk_init();
    GtkWindow *owner = GTK_WINDOW(gtk_window_new());
    gtk_window_present(owner);
    bs_agents(owner);
    GListModel *windows = gtk_window_get_toplevels();
    Agents *a = NULL;
    for (guint i = 0; i < g_list_model_get_n_items(windows); ++i) {
        g_autoptr(GtkWindow) win = g_list_model_get_item(windows, i);
        a = g_object_get_data(G_OBJECT(win), "agents");
        if (a) break;
    }
    g_assert_nonnull(a);
    g_assert_true(gtk_window_get_modal(a->window));
    g_assert_false(gtk_widget_is_sensitive(a->create));
    g_assert_false(gtk_widget_is_sensitive(a->inspect));
    agents_example(NULL, a);
    gtk_editable_set_text(GTK_EDITABLE(a->id), "../bad");
    g_assert_false(gtk_widget_is_sensitive(a->create));
    gtk_editable_set_text(GTK_EDITABLE(a->id), "agent-1");
    g_assert_true(gtk_widget_is_sensitive(a->create));
    g_signal_emit_by_name(a->create, "clicked");
    wait_for_run(a);
    if (!a->config) g_error("%s", gtk_label_get_text(GTK_LABEL(a->status)));
    g_assert_true(scoped_config(a->config, "agent-1"));
    g_assert_false(scoped_config(a->config, "other"));
    g_assert_false(gtk_text_view_get_editable(GTK_TEXT_VIEW(a->text)));
    g_assert_true(gtk_widget_is_sensitive(a->copy));
    g_assert_true(gtk_widget_is_sensitive(a->build));
    g_assert_false(gtk_widget_is_sensitive(a->create));
    g_print("%s", a->config);
    if (argc > 1) {
        g_signal_emit_by_name(a->build, "clicked");
        wait_for_run(a);
        const char *path = gtk_label_get_text(GTK_LABEL(a->status));
        if (!g_file_test(path, G_FILE_TEST_IS_REGULAR)) g_error("%s", path);
        g_assert_true(g_str_has_suffix(path,"JumpLab.bloodstudio-agent-1/build/BloodStudio.rbxl"));
        g_autofree char *expected = g_strdup(path);
        g_assert_true(gtk_widget_is_sensitive(a->inspect));
        g_signal_emit_by_name(a->inspect, "clicked");
        g_assert_cmpstr(opened, ==, expected);
        g_free(opened);
        gtk_window_destroy(owner);
        return 0;
    }
    gtk_editable_set_text(GTK_EDITABLE(a->id), "new");
    g_assert_null(a->config);
    g_assert_false(gtk_widget_is_sensitive(a->copy));
    g_assert_false(gtk_widget_is_sensitive(a->build));
    gtk_editable_set_text(GTK_EDITABLE(a->id), "agent-1");
    g_signal_emit_by_name(a->create, "clicked");
    wait_for_run(a);
    g_assert_null(a->config);
    g_assert_false(gtk_widget_is_sensitive(a->copy));
    gtk_window_destroy(a->window);
    gtk_window_destroy(owner);
    return 0;
}
'''


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config")
                     and shutil.which("node") and os.environ.get("BLOODSTUDIO_TEST_DISPLAY"),
                     "requires Linux, node and a BLOODSTUDIO_TEST_DISPLAY test compositor")
class NativeAgentsTest(unittest.TestCase):
    def exercise(self, build):
        if subprocess.run(["pkg-config", "--exists", *PACKAGES]).returncode:
            self.skipTest("requires GTK4 and Jansson")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *PACKAGES], text=True)
        with tempfile.TemporaryDirectory(prefix="MCP test ") as temp:
            root = Path(temp)
            example = root / "examples/JumpLab"
            example.mkdir(parents=True)
            original = ROOT / "examples/JumpLab"
            for name in ("JumpLab.project.json", "Jump.server.luau", "TrailGuide.client.luau",
                         "Victory.server.luau", "rokit.toml"):
                shutil.copyfile(original / name, example / name)
            before = {p.name: p.read_bytes() for p in example.iterdir()}
            (root / "agents").mkdir()
            for filename in ("bloodstudio.mjs", "protocol.mjs", "workspace.mjs"):
                shutil.copyfile(ROOT / "agents" / filename, root / "agents" / filename)
            (root / "build").mkdir()
            program = root / "build/TestAgents"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-I", ROOT / "studio/native", "-x", "c", "-",
                            *shlex.split(flags), "-o", program], input=PROGRAM, text=True, check=True)
            env = dict(os.environ, XDG_RUNTIME_DIR=temp, XDG_CACHE_HOME=temp, HOME=temp,
                       XDG_CONFIG_HOME=temp, XDG_DATA_HOME=temp, G_DEBUG="fatal-criticals")
            env.pop("BLOODSTUDIO_BIN", None)
            wrapper = Path(env["BLOODSTUDIO_TEST_DISPLAY"]).resolve(strict=True)
            result = subprocess.run([wrapper, program, *(["build"] if build else [])], env=env,
                                    cwd=root, check=True, stdout=subprocess.PIPE, timeout=30)
            config = json.loads(result.stdout)["mcpServers"]["bloodstudio"]
            self.assertEqual(config["args"][1:], ["mcp", "--project", str(example.resolve()),
                                                  "--manifest", "JumpLab.project.json",
                                                  "--workspace", "agent-1"])
            copy = example.parent / "JumpLab.bloodstudio-agent-1"
            self.assertTrue((copy / "Jump.server.luau").is_file())
            self.assertEqual((copy / "build/BloodStudio.rbxl").is_file(), build)
            # Exercise the exact stdio configuration emitted by GTK. Only a
            # temporary sample exists here. No client credentials are needed.
            path = "Jump.server.luau"
            def rpc(index, name, **args):
                return {"jsonrpc": "2.0", "id": index, "method": "tools/call",
                        "params": {"name": name, "arguments": args}}
            messages = [
                {"jsonrpc": "2.0", "id": 1, "method": "initialize",
                 "params": {"protocolVersion": "2025-06-18", "capabilities": {},
                            "clientInfo": {"name": "desktop-test", "version": "1"}}},
                {"jsonrpc": "2.0", "method": "notifications/initialized"},
                rpc(2, "read_script", path=path),
                rpc(3, "edit_script", path=path, find="JUMP_HEIGHT = 8", replace="JUMP_HEIGHT = 16"),
                rpc(4, "read_script", path=path),
                rpc(5, "list_scripts", workspace="other"),
                rpc(6, "publish"),
            ]
            if build:
                messages.append(rpc(7, "build_place"))
            self.assertEqual(Path(config["command"]).resolve(), Path(shutil.which("node")).resolve())
            self.assertEqual(Path(config["args"][0]), root / "agents/bloodstudio.mjs")
            lines = subprocess.run([config["command"], *config["args"]], cwd=root, env=env,
                                   input="".join(json.dumps(m) + "\n" for m in messages),
                                   text=True, stdout=subprocess.PIPE, timeout=30, check=True)
            replies = {item["id"]: item for item in map(json.loads, lines.stdout.splitlines())}
            self.assertIn("JUMP_HEIGHT = 8", replies[2]["result"]["structuredContent"]["content"])
            self.assertTrue(replies[3]["result"]["structuredContent"]["changed"])
            self.assertIn("JUMP_HEIGHT = 16", replies[4]["result"]["structuredContent"]["content"])
            self.assertEqual(replies[5]["error"]["code"], -32602)
            self.assertEqual(replies[6]["error"]["code"], -32602)
            if build:
                self.assertEqual(replies[7]["result"]["structuredContent"]["path"], "build/BloodStudio.rbxl")
            self.assertFalse((example / "build").exists())
            for name, content in before.items():
                self.assertEqual((example / name).read_bytes(), content)

    def test_scope_and_duplicate(self):
        self.exercise(False)

    @unittest.skipUnless(os.environ.get("ROJO_BIN"), "set ROJO_BIN to a standalone Rojo executable")
    def test_build_copy(self):
        self.exercise(True)


if __name__ == "__main__":
    unittest.main()
