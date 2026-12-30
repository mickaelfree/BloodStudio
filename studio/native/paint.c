// SPDX-License-Identifier: GPL-3.0-only
// One software viewport, owned by the GTK thread. Geometry is supplied by Blood.
#include <gtk/gtk.h>
#include <stdbool.h>
#include <stdint.h>

static cairo_surface_t *frame;
static cairo_t *brush;

void bs_end(void) {
    g_clear_pointer(&brush, cairo_destroy);
}

void bs_begin(int32_t w, int32_t h) {
    bs_end();
    if (frame && (cairo_image_surface_get_width(frame) != w ||
                  cairo_image_surface_get_height(frame) != h))
        g_clear_pointer(&frame, cairo_surface_destroy);
    if (w <= 0 || h <= 0)
        return;
    if (!frame) {
        frame = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
        if (cairo_surface_status(frame) != CAIRO_STATUS_SUCCESS) {
            g_clear_pointer(&frame, cairo_surface_destroy);
            return;
        }
    }
    brush = cairo_create(frame);
    cairo_set_line_join(brush, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(brush, CAIRO_LINE_CAP_ROUND);
    cairo_pattern_t *sky = cairo_pattern_create_linear(0, 0, 0, h);
    cairo_pattern_add_color_stop_rgb(sky, 0.00, 0.52, 0.77, 0.99);
    cairo_pattern_add_color_stop_rgb(sky, 0.39, 0.92, 0.97, 1.00);
    cairo_pattern_add_color_stop_rgb(sky, 0.47, 0.86, 0.91, 0.95);
    cairo_pattern_add_color_stop_rgb(sky, 1.00, 0.61, 0.71, 0.80);
    cairo_set_source(brush, sky);
    cairo_paint(brush);
    cairo_pattern_destroy(sky);
}

static void color(uint32_t rgb, double shade, double alpha) {
    cairo_set_source_rgba(brush, ((rgb >> 16) & 255) * shade / 255,
                                 ((rgb >> 8) & 255) * shade / 255,
                                 (rgb & 255) * shade / 255, alpha);
}

void bs_line(float x1, float y1, float x2, float y2,
             uint32_t rgb, float alpha, float thickness) {
    if (!brush || thickness <= 0)
        return;
    color(rgb, 1, alpha);
    cairo_set_line_width(brush, thickness);
    cairo_move_to(brush, x1, y1);
    cairo_line_to(brush, x2, y2);
    cairo_stroke(brush);
}

void bs_quad(float ax, float ay, float bx, float by, float cx, float cy,
             float dx, float dy, uint32_t rgb, float shade, int32_t outline) {
    if (!brush)
        return;
    color(rgb, shade, 1);
    cairo_move_to(brush, ax, ay);
    cairo_line_to(brush, bx, by);
    cairo_line_to(brush, cx, cy);
    cairo_line_to(brush, dx, dy);
    cairo_close_path(brush);
    if (outline == 2) {
        cairo_fill(brush);
        return;
    }
    cairo_fill_preserve(brush);
    if (outline == 1) {
        color(0x003764, 1, 0.6);
        cairo_set_line_width(brush, 3.5);
        cairo_stroke_preserve(brush);
        color(0x00ceff, 1, 1);
        cairo_set_line_width(brush, 2.0);
    } else {
        color(0x102338, 1, 0.12);
        cairo_set_line_width(brush, 0.8);
    }
    cairo_stroke(brush);
}

void bs_paint(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer data) {
    (void)area;
    (void)data;
    if (!frame)
        return;
    cairo_save(cr);
    cairo_scale(cr, (double)w / cairo_image_surface_get_width(frame),
                    (double)h / cairo_image_surface_get_height(frame));
    cairo_set_source_surface(cr, frame, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);
}

// Capture the rendered client area after GTK has completed a frame.
bool bs_snapshot(GtkWindow *win, const char *path) {
    GtkWidget *child = gtk_window_get_child(win);
    GskRenderer *renderer = gtk_native_get_renderer(GTK_NATIVE(win));
    if (!child || !gtk_widget_get_mapped(child) || !renderer || !path)
        return false;
    int width = gtk_widget_get_width(child);
    int height = gtk_widget_get_height(child);
    if (width <= 0 || height <= 0)
        return false;
    g_autoptr(GdkPaintable) view = gtk_widget_paintable_new(child);
    g_autoptr(GdkPaintable) image = gdk_paintable_get_current_image(view);
    GtkSnapshot *snap = gtk_snapshot_new();
    gdk_paintable_snapshot(image, snap, width, height);
    g_autoptr(GskRenderNode) node = gtk_snapshot_free_to_node(snap);
    if (!node)
        return false;
    graphene_rect_t bounds = GRAPHENE_RECT_INIT(0, 0, width, height);
    g_autoptr(GdkTexture) texture = gsk_renderer_render_texture(renderer, node, &bounds);
    return texture && gdk_texture_save_to_png(texture, path);
}
