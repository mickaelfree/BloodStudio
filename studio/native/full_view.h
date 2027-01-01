// SPDX-License-Identifier: GPL-3.0-only
// The full picture of a place, made by bloodstudio-view beside this window
// (studio/view/README.md). This file starts it, carries its orders and shows
// its pictures. Without it, or while it prepares, the parts are drawn as boxes.
#include <fcntl.h>
#include <sys/mman.h>

#define FULL_PIXELS (2560 * 1440)
#define FULL_LATE 100000 // microseconds. Later pictures than that do not follow a hand
#define FULL_GOOD 60000

typedef struct {
    GSubprocess *child;
    GCancellable *stop;
    GOutputStream *in;
    GDataInputStream *out;
    GString *waiting;
    char *sending;
    uint8_t *memory;
    int place;             // the file shown, kept for the next start
    int slot, w, h;        // where the next picture goes, and its size
    double detail;         // points drawn per point of the screen
    bool shown, drawing;   // a picture is on the screen, another is being made
    bool resend, changed;  // Blood must tell every part again, or draw again
    bool gave_up;
    char *last, *next;     // the last order to draw, and one that waits
    gint64 asked;
    guint sized;
    int late, total, missing;
    int64_t pictures;
} FullView;

// The place of an existing game, a play, and the blocks of a new game.
enum { FULL_EDIT, FULL_PLAY, FULL_SCENE, FULL_VIEWS };
static FullView full[FULL_VIEWS] = { { .place = -1, .detail = 1 }, { .place = -1, .detail = 1 }, { .place = -1, .detail = 1 } };
static cairo_surface_t *full_scene; // the picture under the blocks of a new game
static GtkWidget *full_choice, *full_get;
static bool full_fast, full_insists, full_downloading;

// Lines of the program of a play for the game, until Blood reads them.
static GString *full_lines;
static void full_heard(void) { if (full_lines) g_string_truncate(full_lines, 0); }

static void full_read_line(FullView *v);
void bs_set(int32_t field, const uint8_t *text, size_t n);
static void full_draw(FullView *v, const char *order);
extern void bs_binary_full(cairo_surface_t *picture); // binary_edit.h
extern void bs_binary_full_size(int *w, int *h, int *scale);
extern void bs_binary_full_changed(void);

static char *full_file(void) { return g_build_filename(g_get_user_config_dir(), "BloodStudio", "rendu", NULL); }

static FullView *full_now(void) { return &full[live_on ? FULL_PLAY : binary_dock ? FULL_EDIT : FULL_SCENE]; }
static FullView *full_of(int32_t field) { return &full[field == 36 ? FULL_SCENE : field - 32]; }

extern void bs_backdrop(cairo_surface_t *picture); // paint.c

static void full_label(void) {
    if (!full_choice) return;
    FullView *v = full_now();
    bool fast = full_fast || v->gave_up;
    gtk_button_set_label(GTK_BUTTON(full_choice), fast ? "Rendu : rapide" : "Rendu : complet");
    gtk_widget_set_tooltip_text(full_choice, v->gave_up && !full_fast
        ? "Le rendu complet ne peut pas suivre sur cette machine. Cliquez pour l’essayer quand même."
        : fast ? "Des boîtes de couleur. Cliquez pour les formes, les textures et la lumière."
               : "Formes, textures et lumière. Cliquez pour des boîtes de couleur, plus rapides.");
    visible(full_choice, v->place >= 0);
    const char *key = g_getenv("ROBLOX_API_KEY");
    visible(full_get, v->child && v->missing > 0 && key && *key && !full_downloading);
    if (v->missing > 0) {
        g_autofree char *text = g_strdup_printf("Télécharger les formes (%d)", v->missing);
        gtk_button_set_label(GTK_BUTTON(full_get), text);
    }
}

static void full_show(FullView *v, cairo_surface_t *picture) {
    if (v == &full[FULL_EDIT]) { bs_binary_full(picture); return; }
    if (v == &full[FULL_SCENE]) {
        g_clear_pointer(&full_scene, cairo_surface_destroy);
        if (picture) full_scene = cairo_surface_reference(picture);
        post(156, 0, 0, 0); // Blood draws the rest on it
        return;
    }
    g_clear_pointer(&live.frame, cairo_surface_destroy);
    if (picture) { live.frame = cairo_surface_reference(picture); ++live.pictures; }
    if (live.view) gtk_widget_queue_draw(live.view);
}

// `keep`: the last picture stays until the next program has one.
static void full_stop(FullView *v, bool keep) {
    if (v->child) {
        g_cancellable_cancel(v->stop);
        g_subprocess_force_exit(v->child);
        // The picture on the screen is in the memory given back below.
        if (v->shown && keep) {
            const uint8_t *from = v->memory + (size_t)FULL_PIXELS * 4 * (size_t)(1 - v->slot);
            cairo_surface_t *copy = cairo_image_surface_create(CAIRO_FORMAT_RGB24, v->w, v->h);
            if (cairo_surface_status(copy) == CAIRO_STATUS_SUCCESS) {
                int stride = cairo_image_surface_get_stride(copy);
                for (int y = 0; y < v->h; ++y)
                    memcpy(cairo_image_surface_get_data(copy) + (size_t)y * (size_t)stride, from + (size_t)y * (size_t)v->w * 4, (size_t)v->w * 4);
                cairo_surface_mark_dirty(copy);
                full_show(v, copy);
            } else keep = false;
            cairo_surface_destroy(copy);
        }
        g_clear_object(&v->child);
        g_clear_object(&v->stop);
        g_clear_object(&v->out);
        v->in = NULL;
        v->sending = NULL;
        g_string_free(v->waiting, TRUE);
        v->waiting = NULL;
    }
    if (v->shown && !keep) {
        v->shown = false;
        v->changed = true;
        full_show(v, NULL);
        if (v == &full[FULL_EDIT]) bs_binary_full_changed();
    }
    if (v->memory) munmap(v->memory, (size_t)FULL_PIXELS * 8);
    v->memory = NULL;
    g_clear_pointer(&v->last, g_free);
    g_clear_pointer(&v->next, g_free);
    v->drawing = false;
    v->late = v->total = 0;
    v->missing = -1; // not known yet
}

static void full_flush(FullView *v);

// GIO would write as much as it is given in one go, and wait for a program that
// is busy: the window would stop. Now what does not fit is sent later.
static void never_wait(GOutputStream *in) {
    int fd = -1;
    g_object_get(in, "fd", &fd, NULL);
    if (fd < 0 || fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK) == -1) g_printerr("The window may wait for a program\n");
}

// A cancelled operation belongs to a program that was stopped: touch nothing.
static void full_sent(GObject *source, GAsyncResult *result, gpointer data) {
    FullView *v = g_object_get_data(source, "view");
    g_autofree char *text = data;
    g_autoptr(GError) error = NULL;
    g_output_stream_write_all_finish(G_OUTPUT_STREAM(source), result, NULL, &error);
    if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || G_OUTPUT_STREAM(source) != v->in) return;
    v->sending = NULL;
    if (!error) full_flush(v); // the reader explains a broken pipe
}

static void full_flush(FullView *v) {
    if (!v->in || v->sending || !v->waiting->len) return;
    gsize size = v->waiting->len;
    v->sending = g_string_free(v->waiting, FALSE);
    v->waiting = g_string_new(NULL);
    g_output_stream_write_all_async(v->in, v->sending, size, G_PRIORITY_DEFAULT, v->stop, full_sent, v->sending);
}

static void full_start(FullView *v) {
    if (full_fast || v->gave_up || v->place < 0 || v->child) return;
    g_autofree char *tool = live_tool("bloodstudio-view");
    if (!tool || !g_file_test(tool, G_FILE_TEST_IS_EXECUTABLE)) { v->gave_up = true; return; }
    int memory = memfd_create("bloodstudio-view", MFD_CLOEXEC);
    if (memory < 0) return;
    void *at = ftruncate(memory, (off_t)FULL_PIXELS * 8) ? MAP_FAILED
        : mmap(NULL, (size_t)FULL_PIXELS * 8, PROT_READ | PROT_WRITE, MAP_SHARED, memory, 0);
    g_autofree char *path = g_strdup_printf("/proc/self/fd/%d", v->place);
    int place = open(path, O_RDONLY | O_CLOEXEC); // from its beginning
    if (at == MAP_FAILED || place < 0) { close(memory); if (place >= 0) close(place); return; }
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    g_subprocess_launcher_unsetenv(launcher, "ROBLOX_API_KEY");
    g_subprocess_launcher_take_fd(launcher, memory, 3);
    g_subprocess_launcher_take_fd(launcher, place, 4);
    v->child = g_subprocess_launcher_spawn(launcher, NULL, tool, v == &full[FULL_PLAY] ? "play" : NULL, NULL);
    if (!v->child) { munmap(at, (size_t)FULL_PIXELS * 8); return; }
    v->memory = at;
    v->stop = g_cancellable_new();
    v->in = g_subprocess_get_stdin_pipe(v->child);
    never_wait(v->in);
    g_object_set_data(G_OBJECT(v->in), "view", v);
    v->out = g_data_input_stream_new(g_subprocess_get_stdout_pipe(v->child));
    v->waiting = g_string_new(NULL);
    v->slot = 0;
    full_read_line(v);
}

static void full_give_up(FullView *v, const char *why) {
    full_stop(v, false);
    v->gave_up = true;
    bs_set(8, (const uint8_t *)why, strlen(why));
    full_label();
}

// drawn NUMBER SLOT W H MICROSECONDS
static void full_drawn(FullView *v) {
    gint64 took = g_get_monotonic_time() - v->asked;
    v->drawing = false;
    cairo_surface_t *picture = cairo_image_surface_create_for_data(
        v->memory + (size_t)FULL_PIXELS * 4 * (size_t)v->slot, CAIRO_FORMAT_RGB24, v->w, v->h, v->w * 4);
    v->slot = 1 - v->slot;
    v->shown = true;
    ++v->pictures;
    full_show(v, picture);
    cairo_surface_destroy(picture);
    // The first pictures prepare the graphics card. Files make others late.
    if (v->pictures > 3 && v->missing >= 0) {
        v->late = took > FULL_GOOD ? v->late + 1 : 0;
        if (v->late >= 3 && v->detail > 0.5) { v->detail *= 0.75; v->late = 0; }
        else if (v->late >= 3 && took > FULL_LATE && !full_insists) {
            full_give_up(v, "Le rendu complet est trop lent sur cette machine : rendu rapide.");
            return;
        }
    }
    if (v->next) {
        g_autofree char *order = g_steal_pointer(&v->next);
        full_draw(v, order);
    }
}

static void full_line(GObject *source, GAsyncResult *result, gpointer data) {
    FullView *v = data;
    g_autoptr(GError) error = NULL;
    g_autofree char *line = g_data_input_stream_read_line_finish_utf8(G_DATA_INPUT_STREAM(source), result, NULL, &error);
    if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || G_DATA_INPUT_STREAM(source) != v->out) return;
    if (!line) { full_give_up(v, "Le rendu complet s’est arrêté : rendu rapide."); return; }
    g_auto(GStrv) words = g_strsplit(line, "\t", 7);
    guint n = g_strv_length(words);
    if (n >= 6 && !strcmp(words[0], "drawn") && v->drawing) full_drawn(v);
    else if (n >= 4 && !strcmp(words[0], "read")) {
        v->total = atoi(words[2]);
        bool done = !strcmp(words[1], words[2]);
        // -1: files are still coming, so a late picture says nothing.
        v->missing = done ? atoi(words[3]) : -1;
        full_label();
        // The same view again, with what came.
        const char *latest = v->next ? v->next : v->last;
        if (latest) { g_autofree char *order = g_strdup(latest); full_draw(v, order); }
    } else if (n >= 1 && !strcmp(words[0], "fresh")) {
        // More to show from the same eye. A play draws without end.
        const char *latest = v->next ? v->next : v->last;
        if (v != &full[FULL_PLAY] && latest) { g_autofree char *order = g_strdup(latest); full_draw(v, order); }
    } else if (n >= 4 && (!strcmp(words[0], "canvas") || !strcmp(words[0], "pressed") || !strcmp(words[0], "pointed"))) {
        if (!full_lines) full_lines = g_string_new(NULL);
        if (v == &full[FULL_PLAY] && full_lines->len < 1 << 20) g_string_append_printf(full_lines, "%s\n", line);
    } else if (n >= 2 && !strcmp(words[0], "wants")) {
        if (!strcmp(words[1], "0")) v->missing = 0; // and no "read" will come
    } else if (n >= 2 && !strcmp(words[0], "fail")) {
        g_autofree char *why = g_strdup_printf("Rendu rapide : %s", words[1]);
        full_give_up(v, why);
        return;
    }
    if (v->out) full_read_line(v);
}

static void full_read_line(FullView *v) {
    g_data_input_stream_read_line_async(v->out, G_PRIORITY_DEFAULT, v->stop, full_line, v);
}

static void full_size(FullView *v, int *w, int *h, int *scale) {
    *scale = 1;
    if (v == &full[FULL_EDIT]) { bs_binary_full_size(w, h, scale); return; }
    if (v == &full[FULL_SCENE]) {
        *w = gtk_widget_get_width(canvas);
        *h = gtk_widget_get_height(canvas);
        *scale = gtk_widget_get_scale_factor(canvas);
        return;
    }
    *w = live.view ? gtk_widget_get_width(live.view) : 0;
    *h = live.view ? gtk_widget_get_height(live.view) : 0;
    if (live.view) *scale = gtk_widget_get_scale_factor(live.view);
}

// The view had no size yet when its first picture was asked for. Blood asks
// again when it has one: the field of view depends on it.
static gboolean full_sized(gpointer data) {
    FullView *v = data;
    int w, h, scale;
    full_size(v, &w, &h, &scale);
    if (v->child && (w < 1 || h < 1)) return G_SOURCE_CONTINUE;
    v->sized = 0;
    if (!v->child) return G_SOURCE_REMOVE;
    v->changed = true;
    if (v == &full[FULL_EDIT]) bs_binary_full_changed();
    if (v == &full[FULL_SCENE]) post(156, 0, 0, 0);
    return G_SOURCE_REMOVE;
}

// `order` is where the eye is. Only the last one waits.
static void full_draw(FullView *v, const char *order) {
    if (!v->child) return;
    if (v->drawing) {
        g_free(v->next);
        v->next = g_strdup(order);
        return;
    }
    int w, h, scale;
    full_size(v, &w, &h, &scale);
    if (w < 1 || h < 1) {
        if (!v->sized) v->sized = g_timeout_add(50, full_sized, v);
        return;
    }
    double k = fmin(scale * v->detail, sqrt((double)FULL_PIXELS / ((double)w * h)));
    v->w = MAX(1, (int)(w * k));
    v->h = MAX(1, (int)(h * k));
    if (order != v->last) { g_free(v->last); v->last = g_strdup(order); }
    v->drawing = true;
    v->asked = g_get_monotonic_time();
    char points[G_ASCII_DTOSTR_BUF_SIZE]; // of the picture, for one of the view
    g_ascii_formatd(points, sizeof points, "%.4f", k);
    g_string_append_printf(v->waiting, "draw\t%" G_GINT64_FORMAT "\t%d\t%d\t%d\t%s\t%s\n", v->pictures + 1, v->slot, v->w, v->h, order, points);
    full_flush(v);
}

// The place to show, as the bytes of a file. Nothing closes the view. A first
// letter + keeps the picture on the screen: the same place was changed.
static void full_open(FullView *v, const uint8_t *data, size_t n) {
    bool keep = n && data[0] == '+';
    full_stop(v, keep);
    if (v->place >= 0) close(v->place);
    v->place = -1;
    if (n > 1) {
        v->place = memfd_create("place", MFD_CLOEXEC);
        FILE *file = v->place >= 0 ? fdopen(dup(v->place), "w") : NULL;
        bool ok = file && fwrite(data + 1, 1, n - 1, file) == n - 1;
        if (file && fclose(file)) ok = false;
        if (!ok && v->place >= 0) { close(v->place); v->place = -1; }
        if (!keep) { v->gave_up = false; v->detail = 1; v->pictures = 0; }
        full_start(v);
    }
    full_label();
}

static void full_open_file(FullView *v, const char *path) {
    full_stop(v, false);
    full_heard(); // nothing of an earlier play
    if (v->place >= 0) close(v->place);
    v->place = path ? open(path, O_RDONLY | O_CLOEXEC) : -1;
    v->gave_up = v->resend = false;
    v->detail = 1;
    v->pictures = 0;
    full_start(v);
    full_label();
}

// Blood writes "draw" with an eye, "seen" when it read the two last flags of
// full_state, or lines for the program as they are.
static void full_set(FullView *v, const uint8_t *text, size_t n) {
    if (n == 4 && !memcmp(text, "seen", 4)) { v->resend = v->changed = false; return; }
    if (n == 3 && !memcmp(text, "use", 3)) { bs_backdrop(full_scene); return; }
    if (!v->child || !n) return;
    if (n > 5 && !memcmp(text, "draw\t", 5)) {
        g_autofree char *order = copy_text(text + 5, n - 5);
        full_draw(v, order);
        return;
    }
    g_string_append_len(v->waiting, (const char *)text, (gssize)n);
    full_flush(v);
}

static char *full_said(void) { return g_strdup(full_lines ? full_lines->str : ""); }

// "ALIVE SHOWN FREE RESEND CHANGED W H"
static char *full_state(FullView *v) {
    int w, h, scale;
    full_size(v, &w, &h, &scale);
    return g_strdup_printf("%d %d %d %d %d %d %d", v->child != NULL, v->shown, v->child && !v->drawing, v->resend, v->changed, w, h);
}

static void full_toggle(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    FullView *v = full_now();
    bool fast = !(full_fast || v->gave_up);
    full_fast = fast;
    full_insists = !fast;
    g_autofree char *path = full_file(), *dir = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0700);
    if (!g_file_set_contents(path, fast ? "rapide\n" : "complet\n", -1, NULL)) g_printerr("Cannot keep the choice of the picture\n");
    for (int i = 0; i < FULL_VIEWS; ++i) {
        full[i].gave_up = false;
        full[i].detail = 1;
        full[i].pictures = 0;
        if (fast) full_stop(&full[i], false);
        else if (full[i].place >= 0) { full_start(&full[i]); full[i].resend = true; }
        full[i].changed = true;
    }
    bs_binary_full_changed();
    post(156, 0, 0, 0);
    full_label();
}

static void full_download(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    full_downloading = true;
    full_label();
    post(155, 0, 0, 0); // Blood knows the folder of the game
}

static GtkWidget *full_buttons(void) {
    g_autofree char *path = full_file(), *said = NULL;
    if (g_file_get_contents(path, &said, NULL, NULL)) {
        full_fast = g_str_has_prefix(said, "rapide");
        full_insists = g_str_has_prefix(said, "complet");
    }
    GtkWidget *row = box(false, 4);
    full_get = style(gtk_button_new_with_label(""), "chip");
    gtk_widget_set_tooltip_text(full_get, "Les fichiers restent sur cette machine, hors du projet. Votre clé Open Cloud sert à les lire.");
    g_signal_connect(full_get, "clicked", G_CALLBACK(full_download), NULL);
    full_choice = style(gtk_button_new_with_label(""), "chip");
    g_signal_connect(full_choice, "clicked", G_CALLBACK(full_toggle), NULL);
    append(row, full_get);
    append(row, full_choice);
    visible(full_get, false);
    visible(full_choice, false);
    return row;
}

// The download ended: read again what is missing.
static void full_again(void) {
    full_downloading = false;
    for (int i = 0; i < FULL_VIEWS; ++i) full_set(&full[i], (const uint8_t *)"again\n", 6);
    full_label();
}
