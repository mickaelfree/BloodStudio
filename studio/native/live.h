// SPDX-License-Identifier: GPL-3.0-only
// A whole game played in its own page of the document, above the edited scene.
// This file starts the two processes, carries lines and keys, and shows the
// pixels. The world, the movement and the picture are made in live.blood.
//
// 150 is an answer of the game, or `fail` and a reason. 151 turns the camera,
// 152 is a click, 153 the wheel and 154 a key with its Roblox name.
static struct {
    GtkWidget *page, *view, *note, *before;
    GCancellable *stop;
    GSubprocess *maker, *player;
    GOutputStream *in;
    GInputStream *out;
    GString *waiting, *answer;
    char *sending, *program, *parts, *place;
    cairo_surface_t *frame;
    double last_x, last_y;
    int w, h; // of the picture, as last told to Blood
    gint64 pictures;
    bool turned;
} live;

// The screens of the game, see play_gui.h.
void bs_gui_listen(GtkWidget *view);
void bs_gui_draw(const uint8_t *data, size_t size);
void bs_gui_over(cairo_t *cr);
void bs_gui_far(int over);
char *bs_gui_pointer(void);
cairo_surface_t *bs_gui_layer(void);
char *bs_gui_assets(void);
void bs_binary_playing(bool on);
void bs_binary_picture(const uint8_t *pixels, size_t n); // binary_paint.h

static void live_draw(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer data) {
    (void)area; (void)data;
    if (!live.frame) {
        cairo_set_source_rgb(cr, 0.10, 0.12, 0.16);
        cairo_paint(cr);
        return;
    }
    cairo_save(cr);
    cairo_save(cr);
    cairo_scale(cr, (double)w / cairo_image_surface_get_width(live.frame),
                    (double)h / cairo_image_surface_get_height(live.frame));
    cairo_set_source_surface(cr, live.frame, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);
    // The full picture may have more or fewer points than the view.
    if (live.w > 0 && live.h > 0) cairo_scale(cr, (double)w / live.w, (double)h / live.h);
    bs_gui_over(cr);
    cairo_restore(cr);
}

static void live_drag_begin(GtkGestureDrag *g, double x, double y, gpointer data) {
    (void)g; (void)x; (void)y; (void)data;
    gtk_widget_grab_focus(live.view);
    live.last_x = live.last_y = 0;
    live.turned = false;
}

static void live_drag_update(GtkGestureDrag *g, double x, double y, gpointer data) {
    (void)data;
    // A still press stays a click. The left button turns the camera too.
    if (!live.turned && x * x + y * y < 16) return;
    (void)g;
    live.turned = true;
    post(151, 0, (float)(x - live.last_x), (float)(y - live.last_y));
    live.last_x = x;
    live.last_y = y;
}

static void live_drag_end(GtkGestureDrag *g, double x, double y, gpointer data) {
    (void)x; (void)y; (void)data;
    double from_x, from_y;
    if (live.turned || !gtk_gesture_drag_get_start_point(g, &from_x, &from_y)) return;
    post(152, (int)gtk_gesture_single_get_current_button(GTK_GESTURE_SINGLE(g)), (float)from_x, (float)from_y);
}

static gboolean live_wheel(GtkEventControllerScroll *c, double dx, double dy, gpointer data) {
    (void)c; (void)dx; (void)data;
    post(153, 0, 0, (float)-dy);
    return TRUE;
}

// Names of Enum.KeyCode. NULL for a key that a game cannot see here.
static const char *live_key_name(guint key, char letter[2]) {
    static const char *const digits[] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"};
    key = gdk_keyval_to_lower(key);
    if (key >= GDK_KEY_a && key <= GDK_KEY_z) {
        letter[0] = (char)('A' + key - GDK_KEY_a);
        letter[1] = 0;
        return letter;
    }
    if (key >= GDK_KEY_0 && key <= GDK_KEY_9) return digits[key - GDK_KEY_0];
    switch (key) {
        case GDK_KEY_space: return "Space";
        case GDK_KEY_Return: return "Return";
        case GDK_KEY_Tab: return "Tab";
        case GDK_KEY_BackSpace: return "Backspace";
        case GDK_KEY_Shift_L: return "LeftShift";
        case GDK_KEY_Shift_R: return "RightShift";
        case GDK_KEY_Control_L: return "LeftControl";
        case GDK_KEY_Control_R: return "RightControl";
        case GDK_KEY_Up: return "Up";
        case GDK_KEY_Down: return "Down";
        case GDK_KEY_Left: return "Left";
        case GDK_KEY_Right: return "Right";
        default: return NULL;
    }
}

static GHashTable *live_held; // names of the keys now down, without repeats

static void live_key(guint key, bool down) {
    char letter[2];
    const char *name = live_key_name(key, letter);
    if (!name) return;
    if (!live_held) live_held = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    if (down ? !g_hash_table_add(live_held, g_strdup(name)) : !g_hash_table_remove(live_held, name)) return;
    bs_path(154, name);
    ((Input *)g_queue_peek_tail(&queue))->value = down;
}

static bool live_pressed(guint key, GdkModifierType state) {
    if (key == GDK_KEY_Escape || (key == GDK_KEY_F5 && (state & GDK_SHIFT_MASK))) { post(15, 0, 0, 0); return true; }
    if (key == GDK_KEY_F5) { post(13, 0, 0, 0); return true; }
    if (key == GDK_KEY_F11) { request(65); return true; }
    if (gtk_window_get_focus(win) != live.view) return false;
    if (state & (GDK_CONTROL_MASK | GDK_ALT_MASK | GDK_SUPER_MASK)) return true;
    keys |= key_bit(key);
    live_key(key, true);
    return true;
}

static void live_blur(GtkEventControllerFocus *c, gpointer data) {
    (void)c; (void)data;
    keys = 0;
    if (!live_held) return;
    GHashTableIter all;
    gpointer name;
    g_hash_table_iter_init(&all, live_held);
    while (g_hash_table_iter_next(&all, &name, NULL)) bs_path(154, name);
    g_hash_table_remove_all(live_held);
}

static void live_build(void) {
    live.view = gtk_drawing_area_new();
    gtk_widget_set_focusable(live.view, TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(live.view), live_draw, NULL, NULL);
    bs_gui_listen(live.view);
    live.note = style(gtk_label_new(""), "title");
    gtk_label_set_wrap(GTK_LABEL(live.note), TRUE);
    gtk_widget_set_halign(live.note, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(live.note, GTK_ALIGN_CENTER);
    live.page = gtk_overlay_new();
    gtk_overlay_set_child(GTK_OVERLAY(live.page), live.view);
    gtk_overlay_add_overlay(GTK_OVERLAY(live.page), live.note);
    GtkGesture *drag = gtk_gesture_drag_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(drag), 0);
    g_signal_connect(drag, "drag-begin", G_CALLBACK(live_drag_begin), NULL);
    g_signal_connect(drag, "drag-update", G_CALLBACK(live_drag_update), NULL);
    g_signal_connect(drag, "drag-end", G_CALLBACK(live_drag_end), NULL);
    gtk_widget_add_controller(live.view, GTK_EVENT_CONTROLLER(drag));
    GtkEventController *wheel = gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
    g_signal_connect(wheel, "scroll", G_CALLBACK(live_wheel), NULL);
    gtk_widget_add_controller(live.view, wheel);
    GtkEventController *focus = gtk_event_controller_focus_new();
    g_signal_connect(focus, "leave", G_CALLBACK(live_blur), NULL);
    gtk_widget_add_controller(live.view, focus);
    gtk_stack_add_named(GTK_STACK(stack), live.page, "play");
}

static void live_failed(const char *reason) {
    g_autofree char *text = g_strdup_printf("fail\t%s\n", reason);
    bs_path(150, text);
}

static void live_flush(void);

// A cancelled operation belongs to a play that has ended: touch nothing.
static void live_sent(GObject *source, GAsyncResult *result, gpointer data) {
    g_autofree char *text = data;
    g_autoptr(GError) error = NULL;
    g_output_stream_write_all_finish(G_OUTPUT_STREAM(source), result, NULL, &error);
    if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || G_OUTPUT_STREAM(source) != live.in) return;
    live.sending = NULL;
    if (!error) live_flush(); // the reader explains a broken pipe
}

static void live_flush(void) {
    if (!live.in || live.sending || !live.waiting || !live.waiting->len) return;
    gsize size = live.waiting->len;
    live.sending = g_string_free(live.waiting, FALSE);
    live.waiting = g_string_new(NULL);
    g_output_stream_write_all_async(live.in, live.sending, size, G_PRIORITY_DEFAULT, live.stop, live_sent, live.sending);
}

static void live_read(void);

static void live_got(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    g_autoptr(GError) error = NULL;
    g_autoptr(GBytes) bytes = g_input_stream_read_bytes_finish(G_INPUT_STREAM(source), result, &error);
    if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || G_INPUT_STREAM(source) != live.out) return;
    gsize size = 0;
    const char *text = bytes ? g_bytes_get_data(bytes, &size) : NULL;
    if (!size) { live_failed("le jeu s’est arrêté sans réponse"); return; }
    g_string_append_len(live.answer, text, (gssize)size);
    // Only one step is asked at a time, so an answer ends the text.
    if (g_str_has_suffix(live.answer->str, "\n.\n") || !strcmp(live.answer->str, ".\n")) {
        g_string_truncate(live.answer, live.answer->len - 2);
        bs_path(150, live.answer->str);
        g_string_truncate(live.answer, 0);
    }
    live_read();
}

static void live_read(void) {
    g_input_stream_read_bytes_async(live.out, 1 << 18, G_PRIORITY_DEFAULT, live.stop, live_got, NULL);
}

static char *live_tool(const char *name) {
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return NULL;
    g_autofree char *here = g_path_get_dirname(exe);
    return g_build_filename(here, name, NULL);
}

#include "full_view.h"

static void live_forget_files(void) {
    if (live.place) g_unlink(live.place);
    g_clear_pointer(&live.place, g_free);
    if (live.program) g_unlink(live.program);
    if (live.parts) g_unlink(live.parts);
    g_clear_pointer(&live.program, g_free);
    g_clear_pointer(&live.parts, g_free);
}

// The program is ready: give it to the process that keeps the game open.
static void live_made(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    g_autofree char *said = NULL, *program = NULL;
    g_autoptr(GError) error = NULL;
    g_subprocess_communicate_utf8_finish(G_SUBPROCESS(source), result, &said, NULL, &error);
    if (g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) || G_SUBPROCESS(source) != live.maker) return;
    gsize size = 0;
    bool ok = g_subprocess_get_successful(live.maker) && g_file_get_contents(live.program, &program, &size, NULL) && size;
    if (ok) full_open_file(&full[FULL_PLAY], live.place);
    live_forget_files();
    if (!ok) { live_failed(said && *said ? g_strstrip(said) : "la commande studio n’a pas préparé le jeu"); return; }
    g_autofree char *helper = live_tool("bloodstudio-luau");
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    char *env[] = {"LANG=C", NULL};
    g_subprocess_launcher_set_environ(launcher, env);
    g_subprocess_launcher_set_cwd(launcher, "/");
    live.player = helper ? g_subprocess_launcher_spawn(launcher, NULL, helper, "--live", "--game", NULL) : NULL;
    if (!live.player) { live_failed("le module Luau est absent, lancez make luau"); return; }
    live.in = g_subprocess_get_stdin_pipe(live.player);
    never_wait(live.in);
    live.out = g_subprocess_get_stdout_pipe(live.player);
    g_autofree char *head = g_strdup_printf("program %zu\n", size);
    g_string_prepend_len(live.waiting, program, (gssize)size);
    g_string_prepend(live.waiting, head);
    live_flush();
    live_read();
}

static char *live_temp(void) {
    char *path = NULL;
    int fd = g_file_open_tmp("bloodstudio-play-XXXXXX", &path, NULL);
    if (fd < 0) return NULL;
    close(fd);
    return path;
}

void bs_live_stop(void) {
    if (!live_on) return;
    live_on = false;
    full_open_file(&full[FULL_PLAY], NULL);
    // The edited view was told nothing during the play.
    if (full[FULL_EDIT].changed) bs_binary_full_changed();
    g_cancellable_cancel(live.stop);
    if (live.maker) g_subprocess_force_exit(live.maker);
    if (live.player) g_subprocess_force_exit(live.player);
    live.in = NULL;
    live.out = NULL;
    live.sending = NULL;
    g_clear_object(&live.stop);
    g_clear_object(&live.maker);
    g_clear_object(&live.player);
    g_string_free(live.waiting, TRUE);
    g_string_free(live.answer, TRUE);
    live.waiting = live.answer = NULL;
    live_forget_files();
    g_clear_pointer(&live.frame, cairo_surface_destroy);
    if (live_held) g_hash_table_remove_all(live_held);
    keys = 0;
    // The page that was visible, unless it has closed meanwhile.
    GtkWidget *back = live.before && gtk_widget_get_parent(live.before) == stack ? live.before : canvas;
    live.before = NULL;
    gtk_stack_set_visible_child(GTK_STACK(stack), back);
    bs_binary_playing(false);
    gtk_widget_grab_focus(back == code_page && code_shown ? code_view : canvas);
}

// Above everything, also after the project below was shown again.
static void live_show(void) {
    if (!live_on) return;
    GtkWidget *now = gtk_stack_get_visible_child(GTK_STACK(stack));
    if (now != live.page) live.before = now;
    gtk_stack_set_visible_child(GTK_STACK(stack), live.page);
    bs_binary_playing(true);
    gtk_widget_grab_focus(live.view);
}

static void live_start(const char *dir, const char *parts) {
    bs_live_stop();
    if (!live.page) live_build();
    g_autofree char *tool = live_tool("studio");
    live.program = live_temp();
    live.place = live_temp();
    if (*parts) live.parts = live_temp();
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    g_subprocess_launcher_unsetenv(launcher, "ROBLOX_API_KEY");
    if (live.program) g_subprocess_launcher_setenv(launcher, "STUDIO_PLAY_PROGRAM", live.program, TRUE);
    if (live.place) g_subprocess_launcher_setenv(launcher, "STUDIO_PLAY_PLACE", live.place, TRUE);
    if (live.parts) g_subprocess_launcher_setenv(launcher, "STUDIO_PLAY_PARTS", live.parts, TRUE);
    bool ready = tool && live.program && (!*parts || (live.parts && g_file_set_contents(live.parts, parts, -1, NULL)));
    if (ready) live.maker = g_subprocess_launcher_spawn(launcher, NULL, tool, "play", dir, NULL);
    if (!live.maker) { live_forget_files(); return; }
    live_on = true;
    bs_gui_far(0);
    live.stop = g_cancellable_new();
    live.waiting = g_string_new(NULL);
    live.answer = g_string_new(NULL);
    g_subprocess_communicate_utf8_async(live.maker, NULL, live.stop, live_made, NULL);
    live_show();
}

static void live_picture(const uint8_t *pixels, size_t n) {
    int w = live.w, h = live.h;
    if (!live_on || w <= 0 || h <= 0 || n != (size_t)w * (size_t)h * 4) return;
    if (live.frame && (cairo_image_surface_get_width(live.frame) != w || cairo_image_surface_get_height(live.frame) != h))
        g_clear_pointer(&live.frame, cairo_surface_destroy);
    if (!live.frame) live.frame = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
    if (cairo_surface_status(live.frame) != CAIRO_STATUS_SUCCESS) { g_clear_pointer(&live.frame, cairo_surface_destroy); return; }
    cairo_surface_flush(live.frame);
    unsigned char *to = cairo_image_surface_get_data(live.frame);
    int stride = cairo_image_surface_get_stride(live.frame);
    for (int y = 0; y < h; ++y) memcpy(to + (size_t)y * (size_t)stride, pixels + (size_t)y * (size_t)w * 4, (size_t)w * 4);
    cairo_surface_mark_dirty(live.frame);
    ++live.pictures;
    gtk_widget_queue_draw(live.view);
}

// Fields 20 to 39 of bs_set and bs_get. live.blood gives them names.
extern void bs_binary_picture_size(int *w, int *h);
static void live_set(int32_t field, const uint8_t *text, size_t n) {
    if (field == 26) { live_picture(text, n); return; }
    if (field == 27) { bs_gui_draw(text, n); return; }
    if (field == 30) { bs_binary_picture(text, n); return; }
    if (field == 32 || field == 33 || field == 36) { full_set(full_of(field), text, n); return; }
    if (field == 37) { full_open(&full[FULL_SCENE], text, n); return; }
    if (field == 34) { full_open(&full[FULL_EDIT], text, n); return; }
    if (field == 35) { full_again(); return; }
    if (field == 38) { full_heard(); return; }
    if (field == 39) { bs_gui_far(n > 0); return; }
    if (field == 24) {
        if (!live_on) return;
        g_string_append_len(live.waiting, (const char *)text, (gssize)n);
        live_flush();
        return;
    }
    g_autofree char *s = copy_text(text, n);
    if (field == 29) {
        g_auto(GStrv) cells = g_strsplit(s, "\t", 4);
        if (g_strv_length(cells) == 4) write_log_at(cells[3], cells[0], cells[1], cells[2]);
        return;
    }
    if (field == 20) {
        char *parts = strchr(s, '\n');
        if (parts) *parts++ = 0;
        live_start(s, parts ? parts : "");
    } else if (field == 23 && live.note) {
        gtk_label_set_text(GTK_LABEL(live.note), s);
        visible(live.note, *s != 0);
    } else if (field == 25) {
        if (!strcmp(s, "stop")) bs_live_stop();
        else live_show();
    }
}

static char *live_get(int32_t field) {
    if (field == 20) return g_strdup(live_on ? "1" : "0");
    if (field == 21) {
        live.w = live.view ? gtk_widget_get_width(live.view) : 0;
        live.h = live.view ? gtk_widget_get_height(live.view) : 0;
        return g_strdup_printf("%d %d", live.w, live.h);
    }
    if (field == 32 || field == 33 || field == 36) return full_state(full_of(field));
    if (field == 28) return bs_gui_pointer();
    if (field == 30) {
        int w, h;
        bs_binary_picture_size(&w, &h);
        return g_strdup_printf("%d %d", w, h);
    }
    if (field == 31) return bs_gui_assets();
    if (field == 38) return full_said();
    char x[G_ASCII_DTOSTR_BUF_SIZE], y[G_ASCII_DTOSTR_BUF_SIZE];
    g_ascii_dtostr(x, sizeof x, (double)current.x);
    g_ascii_dtostr(y, sizeof y, (double)current.y);
    return g_strconcat(x, " ", y, NULL);
}
