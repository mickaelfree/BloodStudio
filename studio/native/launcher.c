// SPDX-License-Identifier: GPL-3.0-only
// Linux XDG application entry, created only after an explicit confirmation.
#include <gtk/gtk.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>

// files.c writes a temporary file then links it atomically, without replacement.
extern bool bs_save_copy(const uint8_t *, size_t, const uint8_t *, size_t);

typedef struct {
    GtkWindow *owner;
    char *exe, *root, *icon, *target;
} Shortcut;

static void shortcut_free(Shortcut *s) {
    g_clear_object(&s->owner);
    g_free(s->exe);
    g_free(s->root);
    g_free(s->icon);
    g_free(s->target);
    g_free(s);
}
G_DEFINE_AUTOPTR_CLEANUP_FUNC(Shortcut, shortcut_free)

static gboolean usable_path(const char *path) {
    if (!path || !g_path_is_absolute(path) || !g_utf8_validate(path, -1, NULL))
        return FALSE;
    for (const char *p = path; *p; p = g_utf8_next_char(p)) {
        gunichar c = g_utf8_get_char(p);
        if (g_unichar_iscntrl(c) || (c >= 0x2028 && c <= 0x202e) ||
            (c >= 0x2066 && c <= 0x2069)) return FALSE;
    }
    return TRUE;
}

static Shortcut *shortcut_paths(void) {
    const char *data = g_get_user_data_dir();
    g_autoptr(Shortcut) s = g_new0(Shortcut, 1);
    s->exe = g_file_read_link("/proc/self/exe", NULL);
    if (!usable_path(s->exe) || !usable_path(data)) return NULL;
    g_autofree char *folder = g_path_get_dirname(s->exe);
    s->root = g_path_get_dirname(folder);
    s->icon = g_build_filename(s->root, "docs", "media", "bloodstudio.png", NULL);
    s->target = g_build_filename(data, "applications", "BloodStudio.desktop", NULL);
    return g_steal_pointer(&s);
}

static const char *conflict(Shortcut *s) {
    // GIO tests the executable for existence before expanding %% escapes.
    // Avoid creating an unlaunchable shortcut for these paths.
    if (strchr(s->exe, '%'))
        return "Move the editor to a folder without a percent sign and reopen it.";
    struct stat app, running;
    if (stat("/proc/self/exe", &running) || stat(s->exe, &app) ||
        running.st_dev != app.st_dev || running.st_ino != app.st_ino ||
        !g_file_test(s->exe, G_FILE_TEST_IS_EXECUTABLE))
        return "The editor has moved or changed. Reopen it from its permanent folder.";
    if (!g_file_test(s->icon, G_FILE_TEST_IS_REGULAR))
        return "The application icon is missing. Keep the extracted folder together.";
    if (g_file_test(s->target, G_FILE_TEST_EXISTS | G_FILE_TEST_IS_SYMLINK))
        return "BloodStudio.desktop already exists. The existing entry was left unchanged.";
    return NULL;
}

static char *desktop_entry(Shortcut *s) {
    // Exec quoting and field codes are distinct from key-file string escaping.
    // Keep %f outside the quoted executable so it expands to one local file.
    g_autoptr(GString) command = g_string_new("\"");
    for (const char *p = s->exe; *p; ++p) {
        if (strchr("\"\\$`", *p)) g_string_append_c(command, '\\');
        g_string_append_c(command, *p);
    }
    g_string_append(command, "\" %f");
    g_autoptr(GKeyFile) key = g_key_file_new();
    const char *group = G_KEY_FILE_DESKTOP_GROUP;
    g_key_file_set_string(key, group, "Type", "Application");
    g_key_file_set_string(key, group, "Name", "BloodStudio");
    g_key_file_set_string(key, group, "Comment", "Edit Roblox places and Luau scripts");
    g_key_file_set_string(key, group, "Exec", command->str);
    g_key_file_set_string(key, group, "Path", s->root);
    g_key_file_set_string(key, group, "Icon", s->icon);
    g_key_file_set_boolean(key, group, "Terminal", FALSE);
    g_key_file_set_string(key, group, "Categories", "Development;IDE;GTK;");
    g_key_file_set_string(key, group, "Keywords", "Roblox;Luau;RBXL;RBXLX;RBXM;Studio;MCP;Blood;");
    return g_key_file_to_data(key, NULL, NULL);
}

static const char *install_shortcut(Shortcut *s) {
    const char *problem = conflict(s);
    if (problem) return problem;
    g_autofree char *folder = g_path_get_dirname(s->target);
    g_autofree char *entry = desktop_entry(s);
    if (g_mkdir_with_parents(folder, 0700) != 0 ||
        !bs_save_copy((const uint8_t *)s->target, strlen(s->target),
                      (const uint8_t *)entry, strlen(entry)))
        return "Could not create the shortcut. Check the destination and its permissions.";
    return NULL;
}

static void report(GtkWindow *owner, const char *issue, const char *target) {
    g_autoptr(GtkAlertDialog) alert = gtk_alert_dialog_new("%s",
        issue ? "Shortcut not created" : "BloodStudio added to your app launcher");
    g_autofree char *detail = g_strdup_printf("%s\n\n%s",
        issue ? issue : "Search for BloodStudio in your applications.", target ? target : "");
    gtk_alert_dialog_set_detail(alert, detail);
    gtk_alert_dialog_show(alert, owner);
}

static void confirmed_shortcut(GObject *source, GAsyncResult *result, gpointer data) {
    g_autoptr(Shortcut) s = data;
    if (gtk_alert_dialog_choose_finish(GTK_ALERT_DIALOG(source), result, NULL) != 1 ||
        !gtk_widget_get_mapped(GTK_WIDGET(s->owner))) return;
    report(s->owner, install_shortcut(s), s->target);
}

void bs_launcher(GtkWindow *win) {
    g_autoptr(Shortcut) s = shortcut_paths();
    if (!s) {
        report(win, "The editor and application data paths must be absolute, readable UTF-8.", NULL);
        return;
    }
    const char *problem = conflict(s);
    if (problem) {
        report(win, problem, s->target);
        return;
    }
    g_autoptr(GtkAlertDialog) dialog = gtk_alert_dialog_new("Add BloodStudio to your app launcher?");
    const char *buttons[] = {"Cancel", "Add Shortcut", NULL};
    g_autofree char *detail = g_strdup_printf(
        "This shortcut will open the current editor. Keep its folder in place.\n\n"
        "Editor\n%s\n\nShortcut\n%s", s->exe, s->target);
    gtk_alert_dialog_set_detail(dialog, detail);
    gtk_alert_dialog_set_buttons(dialog, buttons);
    gtk_alert_dialog_set_modal(dialog, TRUE);
    gtk_alert_dialog_set_cancel_button(dialog, 0);
    gtk_alert_dialog_set_default_button(dialog, 0);
    s->owner = g_object_ref(win);
    gtk_alert_dialog_choose(dialog, win, NULL, confirmed_shortcut, g_steal_pointer(&s));
}
