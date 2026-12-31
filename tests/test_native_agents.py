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
void bs_missions(GtkWidget *box) { g_assert_true(GTK_IS_BOX(box)); }
void bs_path(int32_t event, const char *path) {
    g_assert_cmpint(event, ==, 40);
    opened = g_strdup(path);
}

static void wait_for_run(Agents *a) {
    while (!gtk_widget_get_sensitive(a->inputs))
        g_main_context_iteration(NULL, TRUE);
}

static void click_and_wait(Agents *a, GtkWidget *button) {
    g_assert_true(gtk_widget_is_sensitive(button));
    g_signal_emit_by_name(button, "clicked");
    g_assert_false(gtk_widget_is_sensitive(a->load));
    g_assert_false(gtk_widget_is_sensitive(a->inspect));
    wait_for_run(a);
}

static void review_copies(Agents *a, GtkWindow *owner) {
    click_and_wait(a, a->load);
    g_assert_false(gtk_widget_is_sensitive(a->compare));
    g_assert_false(gtk_widget_is_sensitive(a->copy));
    g_autofree char *dir = g_path_get_dirname(a->sample);
    g_autofree char *left = g_strconcat(dir, ".bloodstudio-agent-1/Jump.server.luau", NULL);
    g_assert_true(g_file_set_contents(left, "local jump = 10\n", -1, NULL));
    gtk_editable_set_text(GTK_EDITABLE(a->id), "agent-2");
    click_and_wait(a, a->create);
    g_assert_true(scoped_config(a->config, "agent-2"));
    g_autofree char *right = g_build_filename(a->workspace, "Jump.server.luau", NULL);
    g_autofree char *output = g_build_filename(a->workspace, "build", "BloodStudio.rbxl", NULL);
    g_assert_true(g_file_set_contents(right, "local jump = 20\n", -1, NULL));
    click_and_wait(a, a->load);
    g_assert_cmpstr(selected_id(a, 0), ==, "agent-1");
    g_assert_cmpstr(selected_id(a, 1), ==, "agent-2");
    gtk_drop_down_set_selected(GTK_DROP_DOWN(a->side[0]), 1);
    g_assert_false(gtk_widget_is_sensitive(a->compare));
    gtk_drop_down_set_selected(GTK_DROP_DOWN(a->side[0]), 0);
    click_and_wait(a, a->compare);
    g_assert_true(gtk_widget_is_sensitive(a->build_side[0]));
    g_assert_true(gtk_widget_is_sensitive(a->build_side[1]));
    g_assert_false(gtk_widget_is_sensitive(a->build));
    g_assert_false(gtk_widget_is_sensitive(a->copy));
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text));
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(buf, &start, &end);
    g_autofree char *report = gtk_text_buffer_get_text(buf, &start, &end, FALSE);
    g_assert_nonnull(strstr(report, "CONFLICT"));
    g_assert_nonnull(strstr(report, "local jump = 10"));
    g_assert_nonnull(strstr(report, "local jump = 20"));
    g_assert_true(g_file_set_contents(left, "local jump = 30\n", -1, NULL));
    click_and_wait(a, a->build_side[1]);
    g_assert_nonnull(strstr(gtk_label_get_text(GTK_LABEL(a->status)), "Inputs changed"));
    g_assert_false(gtk_widget_is_sensitive(a->inspect));
    g_assert_false(gtk_widget_is_sensitive(a->build_side[0]));
    g_assert_false(g_file_test(output, G_FILE_TEST_EXISTS));
    // The test wrapper changes the other copy during the first real Rojo
    // build. The RBXL exists, but inspection must stay unavailable.
    click_and_wait(a, a->compare);
    click_and_wait(a, a->build_side[1]);
    g_assert_nonnull(strstr(gtk_label_get_text(GTK_LABEL(a->status)), "Inputs changed"));
    g_assert_false(gtk_widget_is_sensitive(a->inspect));
    g_assert_false(gtk_widget_is_sensitive(a->build_side[1]));
    g_assert_true(g_file_test(output, G_FILE_TEST_IS_REGULAR));
    click_and_wait(a, a->compare);
    click_and_wait(a, a->build_side[1]);
    g_assert_true(gtk_widget_is_sensitive(a->inspect));
    g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(a->status)), ==, output);
    g_assert_true(g_file_test(output, G_FILE_TEST_IS_REGULAR));
    gtk_drop_down_set_selected(GTK_DROP_DOWN(a->side[1]), 0);
    g_assert_false(gtk_widget_is_sensitive(a->inspect));
    gtk_drop_down_set_selected(GTK_DROP_DOWN(a->side[0]), 1);
    click_and_wait(a, a->compare);
    click_and_wait(a, a->build_side[0]);
    g_assert_true(gtk_widget_is_sensitive(a->inspect));
    g_signal_emit_by_name(a->inspect, "clicked");
    g_assert_cmpstr(opened, ==, output);
    g_free(opened);
    gtk_window_destroy(owner);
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
    g_assert_false(gtk_check_button_get_active(GTK_CHECK_BUTTON(a->preview)));
    if (argc > 1 && !strcmp(argv[1], "photo")) {
        g_assert_true(gtk_widget_is_sensitive(a->preview));
        g_assert_nonnull(strstr(gtk_label_get_text(GTK_LABEL(a->status)), "build/photos"));
        gtk_check_button_set_active(GTK_CHECK_BUTTON(a->preview), TRUE);
        g_assert_true(g_str_has_suffix(a->config, "}"));
        g_assert_nonnull(strstr(a->config, "--photo-preview"));
        gtk_check_button_set_active(GTK_CHECK_BUTTON(a->preview), FALSE);
        g_assert_true(scoped_config(a->config, "agent-1"));
        gtk_check_button_set_active(GTK_CHECK_BUTTON(a->preview), TRUE);
        g_print("%s", a->config);
        gtk_window_destroy(owner);
        return 0;
    }
    g_print("%s", a->config);
    if (argc > 1 && !strcmp(argv[1], "review")) {
        review_copies(a, owner);
        return 0;
    }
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
    def exercise(self, build, review=False, photo=False):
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
            for filename in ("bloodstudio.mjs", "protocol.mjs", "workspace.mjs", "compare.mjs", "mesh.mjs", "art.mjs"):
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
            if review:
                # A trusted test executable delegates to the real Rojo, then
                # simulates a concurrent writer in the unselected workspace.
                left = example.parent / "JumpLab.bloodstudio-agent-1/Jump.server.luau"
                hook = root / "test-rojo"
                hook.write_text(f"""#!{sys.executable}
import os, subprocess, sys
from pathlib import Path
subprocess.run([os.environ['REAL_ROJO'], *sys.argv[1:]], check=True)
left = Path({str(left)!r})
if left.read_text() == "local jump = 30\\n":
    left.write_text("local jump = 40\\n")
""")
                hook.chmod(0o700)
                env["REAL_ROJO"] = str(Path(shutil.which(env["ROJO_BIN"])).absolute())
                env["ROJO_BIN"] = str(hook)
            if photo:
                shutil.copy2(ROOT / "build/bloodstudio-photo",root / "build/bloodstudio-photo")
            args = ["photo"] if photo else ["review"] if review else ["build"] if build else []
            result = subprocess.run([wrapper, program, *args], env=env,
                                    cwd=root, check=True, stdout=subprocess.PIPE, timeout=30)
            config = json.loads(result.stdout)["mcpServers"]["bloodstudio"]
            self.assertEqual(config["args"][1:], ["mcp", "--project", str(example.resolve()),
                                                  "--manifest", "JumpLab.project.json",
                                                  "--workspace", "agent-1"] + (["--photo-preview"] if photo else []))
            copy = example.parent / "JumpLab.bloodstudio-agent-1"
            self.assertTrue((copy / "Jump.server.luau").is_file())
            self.assertEqual((copy / "build/BloodStudio.rbxl").is_file(), build)
            if review:
                second = example.parent / "JumpLab.bloodstudio-agent-2"
                self.assertEqual((copy / "Jump.server.luau").read_text(), "local jump = 40\n")
                self.assertEqual((second / "Jump.server.luau").read_text(), "local jump = 20\n")
                self.assertTrue((second / "build/BloodStudio.rbxl").is_file())
                self.assertFalse((example / "build").exists())
                for name, content in before.items():
                    self.assertEqual((example / name).read_bytes(), content)
                return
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
            if photo:
                from test_photo import tiny
                (copy / "build/photos/frame.png").write_bytes(tiny())
                messages.append(rpc(8, "render_photo", source="frame", output="myicon",format="icon",preview=True))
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
            if photo:
                self.assertEqual(replies[8]["result"]["content"][1]["mimeType"], "image/png")
                self.assertTrue((copy / "build/photos/myicon.png").is_file())
            if build:
                self.assertEqual(replies[7]["result"]["structuredContent"]["path"], "build/BloodStudio.rbxl")
            self.assertFalse((example / "build").exists())
            for name, content in before.items():
                self.assertEqual((example / name).read_bytes(), content)

    @unittest.skipUnless(os.environ.get("ROJO_BIN"), "set ROJO_BIN to a standalone Rojo executable")
    def test_review_and_build_one_copy(self):
        self.exercise(False, review=True)

    @unittest.skipUnless((ROOT / "build/bloodstudio-photo").is_file(), "build photo first")
    def test_opt_in_preview(self):
        self.exercise(False,photo=True)

    def test_scope_and_duplicate(self):
        self.exercise(False)

    @unittest.skipUnless(os.environ.get("ROJO_BIN"), "set ROJO_BIN to a standalone Rojo executable")
    def test_build_copy(self):
        self.exercise(True)


if __name__ == "__main__":
    unittest.main()
