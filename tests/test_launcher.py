# SPDX-License-Identifier: GPL-3.0-only
"""Test the Linux shortcut action only under an isolated XDG data directory."""
from pathlib import Path
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = r'''
#include "launcher.c"
#include <gio/gdesktopappinfo.h>
void bs_path(int32_t event, const char *path) { (void)event; (void)path; }

static GtkWidget *lookup(GtkWidget *parent, const char *text) {
    if (GTK_IS_BUTTON(parent) && !g_strcmp0(gtk_button_get_label(GTK_BUTTON(parent)), text))
        return parent;
    if (GTK_IS_LABEL(parent) && strstr(gtk_label_get_text(GTK_LABEL(parent)), text))
        return parent;
    for (GtkWidget *w = gtk_widget_get_first_child(parent); w; w = gtk_widget_get_next_sibling(w)) {
        GtkWidget *match = lookup(w, text);
        if (match) return match;
    }
    return NULL;
}

static void choose(GtkWindow *owner, Shortcut *s, const char *text) {
    bs_launcher(owner);
    GListModel *windows = gtk_window_get_toplevels();
    for (guint i = 0; i < g_list_model_get_n_items(windows); ++i) {
        g_autoptr(GtkWindow) w = g_list_model_get_item(windows, i);
        if (gtk_window_get_transient_for(w) != owner) continue;
        GtkWidget *button = lookup(GTK_WIDGET(w), text);
        if (!button) continue;
        g_assert_true(gtk_window_get_modal(w));
        g_assert_nonnull(lookup(GTK_WIDGET(w), s->target));
        g_assert_nonnull(lookup(GTK_WIDGET(w), s->exe));
        g_assert_false(g_file_test(s->target, G_FILE_TEST_EXISTS));
        g_signal_emit_by_name(button, "clicked");
        while (g_main_context_iteration(NULL, FALSE)) {}
        return;
    }
    g_error("Missing shortcut confirmation");
}

int main(int argc, char **argv) {
    // When launched from the generated entry, record the path received as %f.
    if (argc == 2) {
        g_assert_true(g_file_set_contents("received.txt", argv[1], -1, NULL));
        return 0;
    }
    g_assert_cmpint(argc, ==, 3);
    g_autoptr(Shortcut) s = shortcut_paths();
    g_assert_nonnull(s);
    g_assert_cmpstr(s->target, ==, argv[2]);
    g_assert_false(usable_path("/bad\nExec=anything"));
    g_assert_false(usable_path("relative"));
    if (!strcmp(argv[1], "conflict")) {
        g_assert_nonnull(install_shortcut(s));
        return 0;
    }
    if (!strcmp(argv[1], "dialogs")) {
        gtk_init();
        GtkWindow *owner = GTK_WINDOW(gtk_window_new());
        gtk_window_present(owner);
        choose(owner, s, "Cancel");
        g_assert_false(g_file_test(s->target, G_FILE_TEST_EXISTS));
        choose(owner, s, "Add Shortcut");
        gtk_window_destroy(owner);
    } else {
        g_assert_null(install_shortcut(s));
    }
    g_assert_true(g_file_test(s->target, G_FILE_TEST_IS_REGULAR));
    g_autoptr(GDesktopAppInfo) app = g_desktop_app_info_new("BloodStudio.desktop");
    g_assert_nonnull(app);
    g_assert_true(g_app_info_should_show(G_APP_INFO(app)));
    g_assert_cmpstr(g_app_info_get_name(G_APP_INFO(app)), ==, "BloodStudio");
    g_assert_cmpstr(g_desktop_app_info_get_filename(app), ==, s->target);
    g_assert_false(g_desktop_app_info_get_boolean(app, "Terminal"));
    g_autofree char *icon = g_desktop_app_info_get_string(app, "Icon");
    g_assert_cmpstr(icon, ==, s->icon);
    return 0;
}
'''


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires the Linux editor build tools")
class LauncherTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        packages = ["gtk4 >= 4.10", "gio-unix-2.0"]
        if subprocess.run(["pkg-config", "--exists", *packages]).returncode:
            raise unittest.SkipTest("requires GTK4 and gio-unix")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *packages], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.harness = Path(work.name) / "TestLauncher"
        src = ROOT / "studio/native"
        subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                        "-I", src, src / "files.c", "-x", "c", "-", *shlex.split(flags),
                        "-o", cls.harness], input=PROGRAM, text=True, check=True)

    def setUp(self):
        work = tempfile.TemporaryDirectory(prefix="Launcher test ")
        self.addCleanup(work.cleanup)
        here = Path(work.name).resolve()
        self.root = here / "Éditeur d'essai"
        self.program = self.root / "build/BloodStudio"
        self.program.parent.mkdir(parents=True)
        shutil.copy2(self.harness, self.program)
        self.icon = self.root / "docs/media/bloodstudio.png"
        self.icon.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / "docs/media/bloodstudio.png", self.icon)
        data = here / "data"
        self.entry = data / "applications/BloodStudio.desktop"
        self.env = dict(os.environ, HOME=here, XDG_DATA_HOME=data, XDG_CONFIG_HOME=here,
                        XDG_STATE_HOME=here, XDG_CACHE_HOME=here, XDG_RUNTIME_DIR=here,
                        DBUS_SESSION_BUS_ADDRESS="disabled:", G_DEBUG="fatal-criticals")

    def exercise(self, mode):
        cmd = [self.program, mode, self.entry]
        if mode == "dialogs":
            cmd.insert(0, Path(os.environ["BLOODSTUDIO_TEST_DISPLAY"]).resolve(strict=True))
        subprocess.run(cmd, check=True, env=self.env, cwd=self.root.parent, timeout=10)

    def test_create_and_preserve_existing(self):
        self.exercise("install")
        if shutil.which("desktop-file-validate"):
            subprocess.run(["desktop-file-validate", self.entry], env=self.env, check=True)
        inode = self.entry.stat().st_ino
        self.exercise("conflict")
        self.assertEqual(self.entry.stat().st_ino, inode)
        self.entry.write_text("Another shortcut")
        self.exercise("conflict")
        self.assertEqual(self.entry.read_text(), "Another shortcut")

    def test_percent_in_package_path_is_refused_before_writing(self):
        new = self.root.with_name("Editor %f")
        self.root.rename(new)
        self.program = new / "build/BloodStudio"
        self.exercise("conflict")
        self.assertFalse(self.entry.parent.exists())

    def test_missing_icon_and_symlink(self):
        self.icon.unlink()
        self.exercise("conflict")
        self.assertFalse(self.entry.parent.exists())
        shutil.copyfile(ROOT / "docs/media/bloodstudio.png", self.icon)
        self.entry.parent.mkdir(parents=True)
        victim = self.root / "untouched"
        self.entry.symlink_to(victim)
        self.exercise("conflict")
        self.assertFalse(victim.exists())
        self.assertTrue(self.entry.is_symlink())

    @unittest.skipUnless(shutil.which("gio"), "requires gio")
    def test_launch_with_local_file(self):
        new = self.root.with_name(r'Editor $`"\test')
        self.root.rename(new)
        self.root = new
        self.program = new / "build/BloodStudio"
        self.exercise("install")
        scene = self.root / "Water & sky %f.rbxl"
        scene.touch()
        subprocess.run(["gio", "launch", self.entry, scene], check=True, env=self.env,
                       cwd=self.root.parent, timeout=5)
        received = self.root / "received.txt"
        for _ in range(100):
            if received.exists():
                break
            time.sleep(.02)
        self.assertEqual(received.read_text(), str(scene))

    @unittest.skipUnless(os.environ.get("BLOODSTUDIO_TEST_DISPLAY"), "requires a test compositor")
    def test_cancel_then_confirm(self):
        self.exercise("dialogs")


if __name__ == "__main__":
    unittest.main()
