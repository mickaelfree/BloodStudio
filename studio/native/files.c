// SPDX-License-Identifier: GPL-3.0-only
// GTK path selection and create-only publication of a local file on Linux.
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef BS_COPY_ONLY
#include <gtk/gtk.h>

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
#endif

// Compare the staged file against the original buffer, including bytes
// outside the typed subset. One bounded read buffer even for a large place.
static bool matches_snapshot(int fd, const uint8_t *data, size_t n) {
    uint8_t block[65536];
    size_t at = 0;
    while (at < n) {
        size_t want = n - at < sizeof(block) ? n - at : sizeof(block);
        ssize_t got = pread(fd, block, want, (off_t)at);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0 || memcmp(block, data + at, (size_t)got))
            return false;
        at += (size_t)got;
    }
    struct stat info;
    return fstat(fd, &info) == 0 && info.st_size >= 0 && (uintmax_t)info.st_size == n;
}

static bool save_new(const char *target, char *tmp, const uint8_t *data, size_t n) {
    int fd = mkstemp(tmp);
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
    bool ok = written == n && fsync(fd) == 0 && matches_snapshot(fd, data, n);
    if (close(fd) != 0)
        ok = false;

    // link() publishes the complete file only if no entry exists at target,
    // including dangling symlinks. Never fall back to replacing the target.
    bool published = ok && link(tmp, target) == 0;
    unlink(tmp);
    return published;
}

bool bs_save_copy(const uint8_t *path, size_t plen, const uint8_t *data, size_t n) {
    static const char pattern[] = ".bloodstudio-XXXXXX";
    if (!path || !plen || plen > SIZE_MAX - sizeof(pattern) || memchr(path, 0, plen) || (!data && n))
        return false;
    // Keep staging on the target filesystem, including relative paths.
    size_t dir = plen;
    while (dir && path[dir - 1] != '/') --dir;
    if (dir == plen) return false;
    char *target = malloc(plen + 1);
    char *tmp = malloc(dir + sizeof(pattern));
    bool ok = false;
    if (target && tmp) {
        memcpy(target, path, plen);
        target[plen] = '\0';
        memcpy(tmp, path, dir);
        memcpy(tmp + dir, pattern, sizeof(pattern));
        ok = save_new(target, tmp, data, n);
    }
    free(tmp);
    free(target);
    return ok;
}
