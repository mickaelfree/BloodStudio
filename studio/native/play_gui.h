// SPDX-License-Identifier: GPL-3.0-only
// The screens of the game over the 3D view, included by paint.c. Blood decides
// what to draw and where. This file keeps one transparent layer, so that only
// the areas that changed are drawn again. The page of the game calls
// bs_gui_listen once with its view, bs_gui_draw with each picture made by
// PlayGui of ../panels, and bs_gui_over after its 3D picture.
#include "../panels/paint.h"

static cairo_surface_t *gui_layer;
static float gui_hover[GUI_NUMBERS];
static bool gui_hovered, gui_far; // gui_far: a button of a screen of the world
static double gui_x = -1, gui_y = -1;
static GtkWidget *gui_view;

// In points of the view.
void bs_gui_point(double x, double y) { gui_x = x; gui_y = y; }
static void gui_motion(GtkEventControllerMotion *c, double x, double y, gpointer data) {
    (void)c; (void)data;
    bs_gui_point(x, y);
}
static void gui_leave(GtkEventControllerMotion *c, gpointer data) {
    (void)c; (void)data;
    bs_gui_point(-1, -1);
}
void bs_gui_listen(GtkWidget *view) {
    gui_view = view;
    GtkEventController *motion = gtk_event_controller_motion_new();
    g_signal_connect(motion, "enter", G_CALLBACK(gui_motion), NULL);
    g_signal_connect(motion, "motion", G_CALLBACK(gui_motion), NULL);
    g_signal_connect(motion, "leave", G_CALLBACK(gui_leave), NULL);
    gtk_widget_add_controller(view, motion);
}
// "x y", or "-1 -1" when the pointer is elsewhere. The caller frees it.
cairo_surface_t *bs_gui_layer(void) { return gui_layer; } // for the tests
char *bs_gui_pointer(void) { return g_strdup_printf("%d %d", (int)floor(gui_x), (int)floor(gui_y)); }

static bool gui_open(int w, int h) {
    if (w < 1 || h < 1 || w > 16384 || h > 16384) return false;
    if (gui_layer && (cairo_image_surface_get_width(gui_layer) != w || cairo_image_surface_get_height(gui_layer) != h))
        g_clear_pointer(&gui_layer, cairo_surface_destroy);
    if (!gui_layer) gui_layer = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (cairo_surface_status(gui_layer) != CAIRO_STATUS_SUCCESS) g_clear_pointer(&gui_layer, cairo_surface_destroy);
    return gui_layer != NULL;
}
// Where the files of the pictures are, one for each number.
char *bs_gui_assets(void) {
    const char *own = g_getenv("BLOODSTUDIO_ASSETS");
    if (own && *own) return g_strdup(own);
    return g_build_filename(g_get_home_dir(), ".cache", "blood-studio", "assets", NULL);
}

static void gui_cursor(bool near, bool far) {
    if (gui_view && (near || far) != (gui_hovered || gui_far)) gtk_widget_set_cursor_from_name(gui_view, near || far ? "pointer" : NULL);
    gui_hovered = near; gui_far = far;
}

// The format is in PlayGui.picture. No bytes: nothing changed.
void bs_gui_draw(const uint8_t *data, size_t size) {
    GuiBytes b = {data, size, false};
    if (!size) return;
    int w = (int)gui_whole(&b), h = (int)gui_whole(&b);
    if (!gui_open(w, h)) return;
    gui_areas(&b, gui_layer, 1, 1);
    // The element that a click would reach.
    bool over = gui_whole(&b) == 1;
    if (over) gui_numbers(&b, gui_hover, GUI_NUMBERS);
    over = over && !b.bad;
    gui_cursor(over, gui_far);
}
// Its mark is in the picture of that screen.
void bs_gui_far(int over) { gui_cursor(gui_hovered, over != 0); }
// Puts the layer, then the mark of the pointer, over the 3D picture.
void bs_gui_over(cairo_t *cr) {
    if (!gui_layer) return;
    cairo_save(cr);
    cairo_set_source_surface(cr, gui_layer, 0, 0);
    cairo_paint(cr);
    if (gui_hovered) gui_mark(cr, gui_hover);
    cairo_restore(cr);
}
