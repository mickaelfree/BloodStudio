// SPDX-License-Identifier: GPL-3.0-only
// One software viewport, owned by the GTK thread. Geometry is supplied by Blood.
#include <gtk/gtk.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "depth_clip.h"
#include "play_gui.h"

static cairo_surface_t *frame, *sky;
static cairo_t *brush;
static BsDepthFrame depth_frame;
// The full picture behind this frame, which also fills the faces.
static cairo_pattern_t *backdrop;
static cairo_surface_t *next_backdrop;

// For the next frame only: see backdrop.blood.
void bs_backdrop(cairo_surface_t *picture);
void bs_backdrop(cairo_surface_t *picture) {
    if (next_backdrop) cairo_surface_destroy(next_backdrop);
    next_backdrop = picture ? cairo_surface_reference(picture) : NULL;
}

void bs_end(void) {
    g_clear_pointer(&brush, cairo_destroy);
    g_clear_pointer(&backdrop, cairo_pattern_destroy);
}

// A low-resolution sky dome sampled from the same vertical field of view as
// the camera. The two vertical basis components are enough for a level horizon.
// Reuse the background for panning, zoom and frames with unchanged pitch.
static void draw_sky(int w, int h, float up, float back) {
    static int last_w, last_h;
    static float last_up, last_back;
    int cols = (w + 7) / 8, rows = (h + 7) / 8;
    if (!sky || w != last_w || h != last_h || up != last_up || back != last_back) {
        g_clear_pointer(&sky, cairo_surface_destroy);
        sky = cairo_image_surface_create(CAIRO_FORMAT_RGB24, cols, rows);
        if (cairo_surface_status(sky) != CAIRO_STATUS_SUCCESS) {
            g_clear_pointer(&sky, cairo_surface_destroy);
            return;
        }
        last_w = w; last_h = h; last_up = up; last_back = back;
        unsigned char *data = cairo_image_surface_get_data(sky);
        int stride = cairo_image_surface_get_stride(sky);
        for (int j = 0; j < rows; ++j) {
            uint32_t *pixels = (uint32_t *)(data + j * stride);
            float y = (0.5f - (j + 0.5f)/rows) / 0.714074f;
            for (int i = 0; i < cols; ++i) {
                float x = ((i + 0.5f)/cols - 0.5f) * w / (0.714074f * h);
                float elevation = (y * up - back) / sqrtf(1 + x*x + y*y);
                float haze = CLAMP(1.0f + elevation/0.35f, 0.0f, 1.0f);
                float zenith = MAX(0.0f, elevation);
                unsigned r = 113.5f + 50*haze - 90*zenith;
                unsigned g = 156.5f + 48*haze - 74*zenith;
                unsigned b = 166.5f + 46*haze - 20*zenith;
                pixels[i] = (r << 16) | (g << 8) | b;
            }
        }
        cairo_surface_mark_dirty(sky);
    }
    cairo_save(brush);
    cairo_scale(brush, (double)w/cols, (double)h/rows);
    cairo_set_source_surface(brush, sky, 0, 0);
    cairo_pattern_set_extend(cairo_get_source(brush), CAIRO_EXTEND_PAD);
    cairo_pattern_set_filter(cairo_get_source(brush), CAIRO_FILTER_BILINEAR);
    cairo_paint(brush);
    cairo_restore(brush);
}

void bs_begin(int32_t w, int32_t h, float up, float back) {
    bs_end();
    if (frame && (cairo_image_surface_get_width(frame) != w ||
                  cairo_image_surface_get_height(frame) != h))
        g_clear_pointer(&frame, cairo_surface_destroy);
    if (w <= 0 || h <= 0) {
        g_clear_pointer(&sky, cairo_surface_destroy);
        return;
    }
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
    cairo_surface_t *picture = g_steal_pointer(&next_backdrop);
    if (!picture) { draw_sky(w, h, up, back); return; }
    cairo_matrix_t fit;
    cairo_matrix_init_scale(&fit, (double)cairo_image_surface_get_width(picture) / w, (double)cairo_image_surface_get_height(picture) / h);
    backdrop = cairo_pattern_create_for_surface(picture);
    cairo_surface_destroy(picture);
    cairo_pattern_set_matrix(backdrop, &fit);
    cairo_pattern_set_extend(backdrop, CAIRO_EXTEND_PAD);
    cairo_pattern_set_filter(backdrop, CAIRO_FILTER_BILINEAR);
    cairo_set_source(brush, backdrop);
    cairo_paint(brush);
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

static void draw_quad(float ax, float ay, float bx, float by, float cx, float cy,
             float dx, float dy, uint32_t rgb, float shade, int32_t outline) {
    if (!brush)
        return;
    // The picture again: it hides the grid and the outlines behind this face.
    if (backdrop) cairo_set_source(brush, backdrop);
    else color(rgb, shade, 1);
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

void bs_face_count(uint64_t count) {
    depth_frame.count = count<=BS_MAX_PLANES ? 0 : BS_MAX_PLANES;
}

void bs_quad(float ax, float ay, float bx, float by, float cx, float cy,
             float dx, float dy, uint32_t rgb, float shade, int32_t outline,
             uint64_t id, float za, float zb, float zc, float zd) {
    if (!brush) return;
    if (depth_frame.count>=BS_MAX_PLANES) {
        draw_quad(ax,ay,bx,by,cx,cy,dx,dy,rgb,shade,outline);
        return;
    }
    BsBinaryFace f={id,{ax,ay,bx,by,cx,cy,dx,dy},shade,{za,zb,zc,zd}};
    cairo_save(brush);
    bs_clip_edit_face(brush,&depth_frame,f,cairo_image_surface_get_width(frame),
                      cairo_image_surface_get_height(frame));
    draw_quad(ax,ay,bx,by,cx,cy,dx,dy,rgb,shade,outline);
    cairo_restore(brush);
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

// A synchronous PNG snapshot holds a reference until the current GTK
// event returns. No chrome, scripts or user metadata enter the image.
cairo_surface_t *bs_photo_capture(void) {
    if (!frame || brush || cairo_surface_status(frame)!=CAIRO_STATUS_SUCCESS) return NULL;
    cairo_surface_flush(frame);
    return cairo_surface_reference(frame);
}

// Capture the rendered client area after GTK has completed a frame.
static bool snapshot(GtkNative *surface, GtkWidget *child, const char *path) {
    GskRenderer *renderer = gtk_native_get_renderer(surface);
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

bool bs_snapshot(GtkWindow *win, const char *path) {
    return snapshot(GTK_NATIVE(win), gtk_window_get_child(win), path);
}

bool bs_snapshot_menu(GtkWidget *button, const char *path) {
    GtkPopover *popup = gtk_menu_button_get_popover(GTK_MENU_BUTTON(button));
    return popup && snapshot(GTK_NATIVE(popup), GTK_WIDGET(popup), path);
}
