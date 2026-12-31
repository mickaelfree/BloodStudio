// SPDX-License-Identifier: GPL-3.0-only
// A small window for the test: the 3D sky of the editor, the screens over it,
// and the real process of a game on the other side of two pipes.
#include <gtk/gtk.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

void bs_gui_listen(GtkWidget *view);
void bs_gui_over(cairo_t *cr);
char *bs_gui_pointer(void);
void bs_paint(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer data);
bool bs_snapshot(GtkWindow *win, const char *path);

static GtkWindow *window;
static GtkWidget *view;
static GOutputStream *to;
static GDataInputStream *from;
static char *line;

static void draw(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer data) {
    bs_paint(area, cr, w, h, data);
    bs_gui_over(cr);
}
static void pump(int turns) {
    for (int i = 0; i < turns; i++) {
        while (g_main_context_iteration(NULL, FALSE)) {}
        g_usleep(5000);
    }
}
bool bs_try_open(int32_t w, int32_t h) {
    if (!gtk_init_check()) return false;
    window = GTK_WINDOW(gtk_window_new());
    gtk_window_set_decorated(window, FALSE);
    view = gtk_drawing_area_new();
    gtk_widget_set_size_request(view, w, h);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(view), draw, NULL, NULL);
    gtk_window_set_child(window, view);
    bs_gui_listen(view);
    gtk_window_present(window);
    pump(20);
    return gtk_widget_get_width(view) == w && gtk_widget_get_height(view) == h;
}
bool bs_try_start(const uint8_t *tool, size_t n) {
    g_autofree char *path = g_strndup((const char *)tool, n);
    GSubprocess *game = g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE, NULL, path, "--live", "--game", NULL);
    if (!game) return false;
    to = g_subprocess_get_stdin_pipe(game);
    from = g_data_input_stream_new(g_subprocess_get_stdout_pipe(game));
    return true;
}
bool bs_try_send(const uint8_t *text, size_t n) {
    return g_output_stream_write_all(to, text, n, NULL, NULL, NULL) && g_output_stream_flush(to, NULL, NULL);
}
// The size of the next line, then its bytes. -1 at the end.
int64_t bs_try_line(void) {
    g_clear_pointer(&line, g_free);
    gsize n = 0;
    line = g_data_input_stream_read_line(from, &n, NULL, NULL);
    return line ? (int64_t)n : -1;
}
void bs_try_copy(uint8_t *out, size_t n) { if (line) memcpy(out, line, MIN(n, strlen(line))); }

// The same signal as a real pointer. False when the drawing did not hear it.
bool bs_try_point(float x, float y) {
    g_autoptr(GListModel) all = gtk_widget_observe_controllers(view);
    for (guint i = 0; i < g_list_model_get_n_items(all); i++) {
        g_autoptr(GObject) one = g_list_model_get_item(all, i);
        if (GTK_IS_EVENT_CONTROLLER_MOTION(one)) g_signal_emit_by_name(one, "motion", (double)x, (double)y);
    }
    g_autofree char *heard = bs_gui_pointer(), *said = g_strdup_printf("%d %d", (int)x, (int)y);
    return !strcmp(heard, said);
}
bool bs_try_shot(const uint8_t *text, size_t n) {
    g_autofree char *path = g_strndup((const char *)text, n);
    gtk_widget_queue_draw(view);
    for (int i = 0; i < 20; i++) {
        pump(4);
        if (bs_snapshot(window, path)) return true;
    }
    return false;
}
