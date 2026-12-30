// SPDX-License-Identifier: GPL-3.0-only
// Included by gtk.c. The trusted sibling executable receives a numeric snapshot
// over stdin. It never sees the caller's filename, document, or script text.
#include <glib/gstdio.h>
#include <signal.h>
#include <unistd.h>

typedef struct {
    GBytes *payload;
    GCancellable *chooser;
    GSubprocess *child;
    GtkWindow *progress;
    char *helper, *folder, *output, *target;
    gboolean cancelled, closing;
} ShotJob;

static ShotJob *shot_active;
// --fusion-test sets an owned path once in lieu of the native file chooser.
// All other steps, including rendering and exclusive publication, are shared.
static char *shot_test_path;
static gboolean shot_test_ok;

static void shot_cleanup(ShotJob *job) {
    if (job->progress) {
        gtk_window_destroy(job->progress);
        g_clear_object(&job->progress);
    }
    if (job->folder) {
        // Only direct children of the private render directory. Never recurse
        // or follow symlinks, even when removing an interrupted encode.
        g_autoptr(GDir) dir = g_dir_open(job->folder, 0, NULL);
        if (dir) {
            const char *entry;
            while ((entry = g_dir_read_name(dir))) {
                g_autofree char *path = g_build_filename(job->folder, entry, NULL);
                g_unlink(path);
            }
        }
        g_rmdir(job->folder);
        g_clear_pointer(&job->folder, g_free);
    }
}

static void shot_finish(ShotJob *job, const char *result) {
    if (job == shot_active) shot_active = NULL;
    if (!job->closing && result) write_log(result);
    shot_cleanup(job);
    g_clear_object(&job->chooser);
    g_clear_object(&job->child);
    g_bytes_unref(job->payload);
    g_free(job->target);
    g_free(job->helper);
    g_free(job->output);
    g_free(job);
}

// The renderer starts FFmpeg itself. Keep both in a dedicated process group.
// Only async-signal-safe functions can run in the forked child before exec.
static void shot_group(gpointer data) {
    (void)data;
    if (setpgid(0, 0) != 0) _exit(126);
}

static void shot_cancel(ShotJob *job) {
    if (job->cancelled) return;
    job->cancelled = TRUE;
    if (job->child) {
        const char *id = g_subprocess_get_identifier(job->child);
        if (id) {
            gint64 pid = g_ascii_strtoll(id, NULL, 10);
            if (pid > 1 && pid <= G_MAXINT) kill(-(pid_t)pid, SIGKILL);
        }
        g_subprocess_force_exit(job->child);
    }
    g_cancellable_cancel(job->chooser);
}

static void shot_shutdown(void) {
    g_clear_pointer(&shot_test_path, g_free);
    ShotJob *job = shot_active;
    if (!job || job->closing) return;
    job->closing = TRUE;
    shot_cancel(job);
    // The main loop may stop before the async completion callback is delivered.
    // Reap the terminated helper now. The callback still owns the job.
    if (job->child) g_subprocess_wait(job->child, NULL, NULL);
    shot_cleanup(job);
}

static void shot_stop(GtkButton *button, gpointer data) {
    gtk_widget_set_sensitive(GTK_WIDGET(button), FALSE);
    shot_cancel(data);
}

static gboolean shot_close(GtkWindow *window, gpointer data) {
    gtk_widget_set_sensitive(GTK_WIDGET(window), FALSE);
    shot_cancel(data);
    return TRUE;
}

static void shot_ready(GObject *child, GAsyncResult *res, gpointer data) {
    ShotJob *job = data;
    gboolean received = g_subprocess_communicate_finish(G_SUBPROCESS(child), res, NULL, NULL, NULL);
    if (!received) {
        g_subprocess_force_exit(job->child);
        g_subprocess_wait(job->child, NULL, NULL);
    }
    if (job->cancelled) {
        shot_finish(job, "Bloodshot · Rendu annulé. Aucune vidéo enregistrée.");
        return;
    }
    if (!received || !g_subprocess_get_successful(job->child)) {
        shot_finish(job, "Bloodshot · Échec du rendu. Vérifiez Vulkan, FFmpeg et l’espace disponible.");
        return;
    }
    GStatBuf st;
    if (g_file_test(job->output, G_FILE_TEST_IS_SYMLINK) || g_stat(job->output, &st) ||
        !S_ISREG(st.st_mode) || st.st_size < 16 || st.st_size > 64 * 1024 * 1024) {
        shot_finish(job, "Bloodshot · Vidéo absente ou supérieure à 64 Mio.");
        return;
    }
    g_autoptr(GMappedFile) movie = g_mapped_file_new(job->output, FALSE, NULL);
    if (!movie || g_mapped_file_get_length(movie) != (gsize)st.st_size ||
        memcmp(g_mapped_file_get_contents(movie) + 4, "ftyp", 4)) {
        shot_finish(job, "Bloodshot · Le fichier produit ne contient pas d’en-tête MP4 valide.");
        return;
    }
    // Only the editor gets the final destination. link() in bs_save_copy also
    // refuses a file created while rendering was in progress.
    shot_test_ok = bs_save_copy((const uint8_t *)job->target, strlen(job->target),
        (const uint8_t *)g_mapped_file_get_contents(movie), g_mapped_file_get_length(movie));
    shot_finish(job, shot_test_ok ? "Bloodshot · Vidéo MP4 enregistrée en 960 × 540 à 24 i/s."
        : "Bloodshot · Écriture refusée. Choisissez un nouveau nom dans un dossier accessible.");
}

static void shot_start(ShotJob *job) {
    if (!job->target || !g_path_is_absolute(job->target) || !g_str_has_suffix(job->target, ".mp4")) {
        shot_finish(job, "Bloodshot · Choisissez un fichier local avec l’extension .mp4.");
        return;
    }
    if (g_file_test(job->target, G_FILE_TEST_EXISTS) || g_file_test(job->target, G_FILE_TEST_IS_SYMLINK)) {
        shot_finish(job, "Bloodshot · Ce fichier existe déjà. Choisissez un nouveau nom.");
        return;
    }
    job->folder = g_dir_make_tmp("bloodstudio-shot-XXXXXX", NULL);
    if (!job->folder) {
        shot_finish(job, "Bloodshot · Création du dossier temporaire impossible.");
        return;
    }
    job->output = g_build_filename(job->folder, "orbit.mp4", NULL);
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    char *env[] = {"LANG=C.UTF-8", "PATH=/usr/bin:/bin", NULL};
    g_subprocess_launcher_set_environ(launcher, env);
    const char *allow[] = {
        "LD_LIBRARY_PATH", "BLOODSHOT_TRACE", "WGPU_BACKEND", "VK_DRIVER_FILES",
        "VK_ICD_FILENAMES", "VK_ADD_DRIVER_FILES", "VK_LAYER_PATH", "DRI_PRIME",
        "XDG_CACHE_HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_DATA_DIRS",
        "XDG_CONFIG_DIRS", "XDG_RUNTIME_DIR"
    };
    for (guint i = 0; i < G_N_ELEMENTS(allow); ++i) {
        const char *value = g_getenv(allow[i]);
        if (value) g_subprocess_launcher_setenv(launcher, allow[i], value, TRUE);
    }
    // A trusted local install can opt into Lavapipe next to the executable.
    // Keep hardware discovery and explicit driver choices intact. Never look
    // for native libraries in the scene directory or the working directory.
    if (!g_getenv("VK_DRIVER_FILES") && !g_getenv("VK_ICD_FILENAMES") &&
        !g_getenv("VK_ADD_DRIVER_FILES")) {
        g_autofree char *base = g_path_get_dirname(job->helper);
        g_autofree char *mesa = g_build_filename(base, "mesa", NULL);
        g_autofree char *manifest = g_build_filename(mesa, "lvp.json", NULL);
        if (!strchr(manifest, ':') && !g_file_test(mesa, G_FILE_TEST_IS_SYMLINK) &&
            !g_file_test(manifest, G_FILE_TEST_IS_SYMLINK) &&
            g_file_test(manifest, G_FILE_TEST_IS_REGULAR)) {
            g_subprocess_launcher_setenv(launcher, "VK_ADD_DRIVER_FILES", manifest, TRUE);
        }
    }
    g_subprocess_launcher_setenv(launcher, "TMPDIR", job->folder, TRUE);
    g_subprocess_launcher_set_cwd(launcher, job->folder);
    g_subprocess_launcher_set_child_setup(launcher, shot_group, NULL, NULL);
    job->child = g_subprocess_launcher_spawn(launcher, NULL, job->helper,
        "--render", job->output, "--size", "960x540", "--fps", "24", "--backend", "ffmpeg", NULL);
    if (!job->child) {
        shot_finish(job, "Bloodshot · Démarrage impossible. Vérifiez les permissions du moteur.");
        return;
    }
    job->progress = GTK_WINDOW(g_object_ref_sink(gtk_window_new()));
    gtk_window_set_title(job->progress, "Bloodshot · BloodStudio");
    gtk_window_set_transient_for(job->progress, win);
    gtk_window_set_destroy_with_parent(job->progress, TRUE);
    gtk_window_set_resizable(job->progress, FALSE);
    GtkWidget *body = box(FALSE, 12);
    gtk_widget_set_margin_top(body, 18);
    gtk_widget_set_margin_bottom(body, 18);
    gtk_widget_set_margin_start(body, 18);
    gtk_widget_set_margin_end(body, 18);
    GtkWidget *spinner = gtk_spinner_new();
    gtk_spinner_start(GTK_SPINNER(spinner));
    append(body, spinner);
    append(body, gtk_label_new("Rendu MP4 en cours…\n960 × 540   ·   24 i/s"));
    GtkWidget *stop = gtk_button_new_with_label("Annuler");
    append(body, stop);
    g_signal_connect(stop, "clicked", G_CALLBACK(shot_stop), job);
    g_signal_connect(job->progress, "close-request", G_CALLBACK(shot_close), job);
    gtk_window_set_child(job->progress, body);
    gtk_window_present(job->progress);
    write_log("Bloodshot · Rendu local de la scène en cours. Vous pouvez continuer l’édition.");
    g_subprocess_communicate_async(job->child, job->payload, NULL, shot_ready, job);
}

static void shot_destination(GObject *source, GAsyncResult *res, gpointer data) {
    ShotJob *job = data;
    g_autoptr(GError) error = NULL;
    g_autoptr(GFile) file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(source), res, &error);
    if (job->cancelled || !file) {
        gboolean dismissed = job->cancelled || g_error_matches(error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED);
        shot_finish(job, dismissed ? NULL : "Bloodshot · Impossible de choisir la destination.");
        return;
    }
    job->target = g_file_get_path(file);
    shot_start(job);
}

void bs_render_shot(const uint8_t *bytes, size_t n) {
    g_autofree char *target = g_steal_pointer(&shot_test_path);
    shot_test_ok = FALSE;
    if (shot_active) {
        write_log("Bloodshot · Un rendu est déjà en cours.");
        return;
    }
    if (!bytes || !n || n > 2097152 || bytes[0] != '[' || bytes[n-1] != ']' || memchr(bytes, 0, n)) {
        write_log("Bloodshot · Scène vide ou géométrie invalide.");
        return;
    }
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    g_autofree char *dir = exe ? g_path_get_dirname(exe) : NULL;
    g_autofree char *helper = dir ? g_build_filename(dir, "bloodstudio-shot", NULL) : NULL;
    if (!helper || g_file_test(helper, G_FILE_TEST_IS_SYMLINK) ||
        !g_file_test(helper, G_FILE_TEST_IS_REGULAR) || !g_file_test(helper, G_FILE_TEST_IS_EXECUTABLE)) {
        write_log("Bloodshot · Moteur bloodstudio-shot absent. Installez le module vidéo ou exportez la source Blood.");
        return;
    }
    ShotJob *job = shot_active = g_new0(ShotJob, 1);
    job->payload = g_bytes_new(bytes, n);
    job->helper = g_steal_pointer(&helper);
    job->chooser = g_cancellable_new();
    if (target) {
        job->target = g_steal_pointer(&target);
        shot_start(job);
        return;
    }
    g_autoptr(GtkFileDialog) dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "Enregistrer une nouvelle vidéo MP4");
    gtk_file_dialog_set_initial_name(dialog, "studio_orbit.mp4");
    gtk_file_dialog_set_modal(dialog, TRUE);
    gtk_file_dialog_save(dialog, win, job->chooser, shot_destination, job);
}
