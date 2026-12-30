// SPDX-License-Identifier: GPL-3.0-only
// GTK path selection and create-only publication of a local file on Linux.
#include <gtk/gtk.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

// The receiver copies the borrowed path before returning.
extern void bs_path(int32_t event, const char *path);

static void chosen(GObject *source, GAsyncResult *result, gpointer data) {
    GtkFileDialog *dialog = GTK_FILE_DIALOG(source);
    g_autoptr(GFile) file = gtk_file_dialog_get_initial_name(dialog)
        ? gtk_file_dialog_save_finish(dialog, result, NULL)
        : gtk_file_dialog_open_finish(dialog, result, NULL);
    g_autofree char *path = file ? g_file_get_path(file) : NULL;
    bs_path(GPOINTER_TO_INT(data), path && g_utf8_validate(path, -1, NULL) ? path : NULL);
}

void bs_choose(GtkWindow *win, int32_t event, const char *suggested) {
    g_autoptr(GtkFileDialog) dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_modal(dialog, TRUE);
    if (suggested) {
        gtk_file_dialog_set_initial_name(dialog, suggested);
        gtk_file_dialog_save(dialog, win, NULL, chosen, GINT_TO_POINTER(event));
    } else {
        gtk_file_dialog_open(dialog, win, NULL, chosen, GINT_TO_POINTER(event));
    }
}

bool bs_save_copy(const uint8_t *path, size_t plen, const uint8_t *data, size_t n) {
    if (!path || !plen || memchr(path, 0, plen) || (!data && n))
        return false;
    g_autofree char *target = g_strndup((const char *)path, plen);
    g_autofree char *dir = g_path_get_dirname(target);
    g_autofree char *tmp = g_build_filename(dir, ".bloodstudio-XXXXXX", NULL);
    int fd = g_mkstemp(tmp);
    if (fd < 0)
        return false;

    size_t written = 0;
    while (written < n) {
        ssize_t count = write(fd, data + written, n - written);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            break;
        written += count;
    }
    bool ok = written == n && fsync(fd) == 0;
    if (close(fd) != 0)
        ok = false;

    // link() publishes the complete file only if no entry exists at target,
    // including dangling symlinks. Never fall back to replacing the target.
    bool published = ok && link(tmp, target) == 0;
    unlink(tmp);
    return published;
}
