// SPDX-License-Identifier: GPL-3.0-only
// The screens of the game over the 3D view, included by paint.c. Blood decides
// what to draw and where. This file keeps one transparent layer, so that only
// the areas that changed are drawn again. The page of the game calls
// bs_gui_listen once with its view, bs_gui_draw with each picture made by
// play_gui.blood, and bs_gui_over after its 3D picture.
enum {
    GUI_X, GUI_Y, GUI_W, GUI_H, GUI_CLIP_X, GUI_CLIP_Y, GUI_CLIP_W, GUI_CLIP_H,
    GUI_BACK, GUI_INK = GUI_BACK + 4, GUI_SIZE = GUI_INK + 4, GUI_RADIUS, GUI_ALIGN_X, GUI_ALIGN_Y,
    GUI_MODE, GUI_WEIGHT, GUI_EDGE, GUI_EDGE_W = GUI_EDGE + 4, GUI_RIM, GUI_RIM_W = GUI_RIM + 4,
    GUI_LEFT, GUI_TOP, GUI_RIGHT, GUI_BOTTOM, GUI_NUMBERS
};
enum { GUI_WRAPPED = 1, GUI_SCALED = 2, GUI_CUT = 4 };
#define GUI_IMAGE 3
// A line is 1.211 em high in Inter, the font measured by the simulator.
#define GUI_LINE 1.211

// A picture of the game, and the same one in the last ImageColor3 used.
typedef struct { cairo_surface_t *plain, *tinted; uint32_t tint; } GuiPicture;
static GHashTable *gui_pictures;
static cairo_surface_t *gui_layer;
static cairo_t *gui_pen;
static PangoLayout *gui_words;
static float gui_hover[GUI_NUMBERS];
static bool gui_hovered;
static double gui_x = -1, gui_y = -1;
static GtkWidget *gui_view;

static void gui_motion(GtkEventControllerMotion *c, double x, double y, gpointer data) {
    (void)c; (void)data;
    gui_x = x; gui_y = y;
}
static void gui_leave(GtkEventControllerMotion *c, gpointer data) {
    (void)c; (void)data;
    gui_x = gui_y = -1;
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
char *bs_gui_pointer(void) { return g_strdup_printf("%d %d", (int)floor(gui_x), (int)floor(gui_y)); }

static void gui_color(cairo_t *cr, const float *c) {
    cairo_set_source_rgba(cr, c[0] / 255, c[1] / 255, c[2] / 255, 1 - c[3]);
}
static void gui_path(cairo_t *cr, double x, double y, double w, double h, double r) {
    cairo_new_path(cr);
    if (r <= 0) { cairo_rectangle(cr, x, y, w, h); return; }
    r = MIN(r, MIN(w, h) / 2);
    cairo_arc(cr, x + w - r, y + r, r, -G_PI_2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, G_PI_2);
    cairo_arc(cr, x + r, y + h - r, r, G_PI_2, G_PI);
    cairo_arc(cr, x + r, y + r, r, G_PI, G_PI + G_PI_2);
    cairo_close_path(cr);
}

static bool gui_open(int w, int h) {
    if (w < 1 || h < 1 || w > 16384 || h > 16384) return false;
    if (gui_layer && (cairo_image_surface_get_width(gui_layer) != w || cairo_image_surface_get_height(gui_layer) != h))
        g_clear_pointer(&gui_layer, cairo_surface_destroy);
    if (!gui_layer) gui_layer = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (cairo_surface_status(gui_layer) != CAIRO_STATUS_SUCCESS) g_clear_pointer(&gui_layer, cairo_surface_destroy);
    return gui_layer != NULL;
}
static void gui_end(void) {
    if (gui_pen && cairo_status(gui_pen) != CAIRO_STATUS_SUCCESS) g_warning("screen not drawn: %s", cairo_status_to_string(cairo_status(gui_pen)));
    g_clear_object(&gui_words);
    g_clear_pointer(&gui_pen, cairo_destroy);
}
// Empties one area, then draws only there until the next call.
static void gui_begin(const float *area) {
    gui_end();
    gui_pen = cairo_create(gui_layer);
    cairo_rectangle(gui_pen, area[0], area[1], area[2], area[3]);
    cairo_clip(gui_pen);
    cairo_set_operator(gui_pen, CAIRO_OPERATOR_CLEAR);
    cairo_paint(gui_pen);
    cairo_set_operator(gui_pen, CAIRO_OPERATOR_OVER);
    cairo_set_line_join(gui_pen, CAIRO_LINE_JOIN_ROUND);
    cairo_font_options_t *options = cairo_font_options_create();
    cairo_font_options_set_antialias(options, CAIRO_ANTIALIAS_GRAY);
    cairo_font_options_set_hint_style(options, CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_hint_metrics(options, CAIRO_HINT_METRICS_OFF);
    gui_words = pango_cairo_create_layout(gui_pen);
    pango_cairo_context_set_font_options(pango_layout_get_context(gui_words), options);
    cairo_font_options_destroy(options);
}

static void gui_font(double size, int weight) {
    g_autoptr(PangoFontDescription) font = pango_font_description_new();
    pango_font_description_set_family(font, "Inter,sans-serif");
    pango_font_description_set_weight(font, (PangoWeight)weight);
    pango_font_description_set_absolute_size(font, size / GUI_LINE * PANGO_SCALE);
    pango_layout_set_font_description(gui_words, font);
    g_autoptr(PangoAttrList) list = pango_attr_list_new();
    pango_attr_list_insert(list, pango_attr_line_height_new_absolute((int)(size * PANGO_SCALE)));
    pango_layout_set_attributes(gui_words, list);
}
static void gui_text(const float *n, const char *text, int bytes) {
    double x = n[GUI_X] + n[GUI_LEFT], y = n[GUI_Y] + n[GUI_TOP];
    double w = n[GUI_W] - n[GUI_LEFT] - n[GUI_RIGHT], h = n[GUI_H] - n[GUI_TOP] - n[GUI_BOTTOM];
    int mode = (int)n[GUI_MODE], ax = (int)n[GUI_ALIGN_X], tw, th;
    double size = n[GUI_SIZE];
    if (size < 1 || w <= 0) return;
    pango_layout_set_text(gui_words, text, bytes);
    pango_layout_set_alignment(gui_words, ax == 0 ? PANGO_ALIGN_LEFT : ax == 1 ? PANGO_ALIGN_CENTER : PANGO_ALIGN_RIGHT);
    pango_layout_set_wrap(gui_words, PANGO_WRAP_WORD_CHAR);
    bool wrapped = mode & GUI_WRAPPED, cut = (mode & GUI_CUT) && !(mode & GUI_SCALED);
    pango_layout_set_width(gui_words, wrapped || cut ? (int)ceil(w * PANGO_SCALE) : -1);
    pango_layout_set_ellipsize(gui_words, cut ? PANGO_ELLIPSIZE_END : PANGO_ELLIPSIZE_NONE);
    pango_layout_set_height(gui_words, cut && wrapped ? (int)(h * PANGO_SCALE) : -1);
    gui_font(size, (int)n[GUI_WEIGHT]);
    pango_layout_get_pixel_size(gui_words, &tw, &th);
    // The simulator chose this size with its own widths: a small difference
    // between two fonts must not push a scaled text out of its box.
    if (mode & GUI_SCALED)
        for (int i = 0; i < 12 && size > 4 && (tw > w + 1 || th > h + 1); i++) {
            size *= 0.95;
            gui_font(size, (int)n[GUI_WEIGHT]);
            pango_layout_get_pixel_size(gui_words, &tw, &th);
        }
    if (!(wrapped || cut)) x += (w - tw) * ax / 2;
    y += (h - th) * n[GUI_ALIGN_Y] / 2;
    if (n[GUI_RIM_W] > 0) {
        cairo_new_path(gui_pen);
        cairo_move_to(gui_pen, x, y);
        pango_cairo_layout_path(gui_pen, gui_words);
        gui_color(gui_pen, n + GUI_RIM);
        cairo_set_line_width(gui_pen, 2 * n[GUI_RIM_W]);
        cairo_stroke(gui_pen);
    }
    gui_color(gui_pen, n + GUI_INK);
    cairo_move_to(gui_pen, x, y);
    pango_cairo_show_layout(gui_pen, gui_words);
}
static void gui_picture_free(gpointer data) {
    GuiPicture *p = data;
    g_clear_pointer(&p->plain, cairo_surface_destroy);
    g_clear_pointer(&p->tinted, cairo_surface_destroy);
    g_free(p);
}
static cairo_surface_t *gui_pixels(int w, int h) {
    cairo_surface_t *made = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (cairo_surface_status(made) == CAIRO_STATUS_SUCCESS) return made;
    cairo_surface_destroy(made);
    return NULL;
}
static uint32_t gui_mix(uint32_t a, uint32_t b) { return (a * b + 127) / 255; }
// Pixels of Blood, or none when the picture is over. Picture 0 empties all.
static void gui_store(uint32_t number, uint32_t w, uint32_t h, const uint8_t *from) {
    if (!gui_pictures) gui_pictures = g_hash_table_new_full(NULL, NULL, NULL, gui_picture_free);
    if (!number) { g_hash_table_remove_all(gui_pictures); return; }
    g_hash_table_remove(gui_pictures, GUINT_TO_POINTER(number));
    cairo_surface_t *made = w && h ? gui_pixels((int)w, (int)h) : NULL;
    if (!made) return;
    unsigned char *to = cairo_image_surface_get_data(made);
    size_t stride = (size_t)cairo_image_surface_get_stride(made);
    for (size_t y = 0; y < h; y++)
        for (size_t x = 0; x < w; x++, from += 4) {
            uint32_t a = from[3], v = a << 24 | gui_mix(from[0], a) << 16 | gui_mix(from[1], a) << 8 | gui_mix(from[2], a);
            memcpy(to + y * stride + x * 4, &v, 4);
        }
    cairo_surface_mark_dirty(made);
    GuiPicture *p = g_new0(GuiPicture, 1);
    p->plain = made;
    g_hash_table_insert(gui_pictures, GUINT_TO_POINTER(number), p);
}
// ImageColor3 multiplies each color.
static cairo_surface_t *gui_tinted(GuiPicture *p, const float *ink) {
    uint32_t r = (uint32_t)CLAMP(ink[0], 0, 255), g = (uint32_t)CLAMP(ink[1], 0, 255), b = (uint32_t)CLAMP(ink[2], 0, 255);
    uint32_t tint = r << 16 | g << 8 | b;
    if (tint == 0xffffff) return p->plain;
    if (p->tinted && p->tint == tint) return p->tinted;
    int w = cairo_image_surface_get_width(p->plain), h = cairo_image_surface_get_height(p->plain);
    if (!p->tinted) p->tinted = gui_pixels(w, h);
    if (!p->tinted) return p->plain;
    p->tint = tint;
    const unsigned char *from = cairo_image_surface_get_data(p->plain);
    unsigned char *to = cairo_image_surface_get_data(p->tinted);
    size_t size = (size_t)cairo_image_surface_get_stride(p->plain) * (size_t)h;
    for (size_t i = 0; i < size; i += 4) {
        uint32_t v;
        memcpy(&v, from + i, 4);
        v = (v & 0xff000000) | gui_mix(v >> 16 & 255, r) << 16 | gui_mix(v >> 8 & 255, g) << 8 | gui_mix(v & 255, b);
        memcpy(to + i, &v, 4);
    }
    cairo_surface_mark_dirty(p->tinted);
    return p->tinted;
}
// One piece: x y w h of the picture, then x y w h on the screen. A negative
// width or height of the picture turns it over.
static void gui_piece(cairo_surface_t *picture, const float *p, bool sharp, double seen) {
    double sx = MIN(p[0], p[0] + p[2]), sy = MIN(p[1], p[1] + p[3]), sw = fabsf(p[2]), sh = fabsf(p[3]);
    if (sw <= 0 || sh <= 0) return;
    // A surface of its own: the neighbours on a sheet never show at the edge.
    int left = (int)floor(sx + 0.001), top = (int)floor(sy + 0.001);
    int right = MIN((int)ceil(sx + sw - 0.001), cairo_image_surface_get_width(picture));
    int bottom = MIN((int)ceil(sy + sh - 0.001), cairo_image_surface_get_height(picture));
    if (right <= left || bottom <= top) return;
    // Whole pixels, so that the pieces meet without a seam. A scale of 0 would
    // stop the drawing of everything after it.
    double x = round(p[4]), y = round(p[5]), w = round(p[4] + p[6]) - x, h = round(p[5] + p[7]) - y;
    if (w <= 0 || h <= 0) return;
    cairo_surface_t *part = cairo_surface_create_for_rectangle(picture, left, top, right - left, bottom - top);
    cairo_save(gui_pen);
    cairo_rectangle(gui_pen, x, y, w, h);
    cairo_clip(gui_pen);
    cairo_translate(gui_pen, p[2] < 0 ? x + w : x, p[3] < 0 ? y + h : y);
    cairo_scale(gui_pen, (p[2] < 0 ? -w : w) / sw, (p[3] < 0 ? -h : h) / sh);
    cairo_set_source_surface(gui_pen, part, left - sx, top - sy);
    cairo_pattern_set_extend(cairo_get_source(gui_pen), CAIRO_EXTEND_PAD);
    cairo_pattern_set_filter(cairo_get_source(gui_pen), sharp ? CAIRO_FILTER_NEAREST : CAIRO_FILTER_GOOD);
    cairo_paint_with_alpha(gui_pen, seen);
    cairo_restore(gui_pen);
    cairo_surface_destroy(part);
}
// A picture that is not on this machine: a neutral frame.
static void gui_missing(const float *n) {
    double seen = 1 - n[GUI_INK + 3];
    if (seen <= 0) return;
    gui_path(gui_pen, n[GUI_X] + 0.5, n[GUI_Y] + 0.5, n[GUI_W] - 1, n[GUI_H] - 1, n[GUI_RADIUS]);
    cairo_set_source_rgba(gui_pen, 0.24, 0.27, 0.32, 0.8 * seen);
    cairo_fill_preserve(gui_pen);
    cairo_set_source_rgba(gui_pen, 0.62, 0.67, 0.74, 0.9 * seen);
    cairo_set_line_width(gui_pen, 1);
    cairo_stroke(gui_pen);
}
typedef struct { const uint8_t *at; size_t left; bool bad; } GuiBytes;
static uint32_t gui_whole(GuiBytes *b) {
    uint32_t v = 0;
    if (b->left < 4) { b->bad = true; return 0; }
    memcpy(&v, b->at, 4);
    b->at += 4; b->left -= 4;
    return GUINT32_FROM_BE(v);
}
static void gui_numbers(GuiBytes *b, float *out, int count) {
    for (int i = 0; i < count; i++) {
        uint32_t v = gui_whole(b);
        memcpy(out + i, &v, 4);
    }
}
// PICTURE SHARP PIECES and the pieces. They are read even when nothing is drawn.
static void gui_image(const float *n, GuiBytes *b, bool drawn) {
    uint32_t number = gui_whole(b);
    bool sharp = gui_whole(b) == 1;
    uint32_t count = gui_whole(b);
    GuiPicture *p = number && gui_pictures ? g_hash_table_lookup(gui_pictures, GUINT_TO_POINTER(number)) : NULL;
    double seen = 1 - n[GUI_INK + 3];
    drawn = drawn && seen > 0;
    if (drawn && !p) gui_missing(n);
    cairo_surface_t *picture = drawn && p ? gui_tinted(p, n + GUI_INK) : NULL;
    cairo_save(gui_pen);
    if (picture && n[GUI_RADIUS] > 0) {
        gui_path(gui_pen, n[GUI_X], n[GUI_Y], n[GUI_W], n[GUI_H], n[GUI_RADIUS]);
        cairo_clip(gui_pen);
    }
    for (float piece[8]; count && !b->bad; count--) {
        gui_numbers(b, piece, 8);
        if (picture && !b->bad) gui_piece(picture, piece, sharp, seen);
    }
    cairo_restore(gui_pen);
}
static void gui_item(uint32_t kind, const float *n, const char *text, int bytes, GuiBytes *b) {
    cairo_save(gui_pen);
    cairo_rectangle(gui_pen, n[GUI_CLIP_X], n[GUI_CLIP_Y], n[GUI_CLIP_W], n[GUI_CLIP_H]);
    cairo_clip(gui_pen);
    double x = n[GUI_X], y = n[GUI_Y], w = n[GUI_W], h = n[GUI_H], r = n[GUI_RADIUS];
    if (r <= 0) { // Whole pixels, so that neighbours meet without a seam.
        w = round(x + w) - round(x); h = round(y + h) - round(y);
        x = round(x); y = round(y);
    }
    bool open = w > 0 && h > 0;
    if (open) {
        if (n[GUI_BACK + 3] < 1) {
            gui_path(gui_pen, x, y, w, h, r);
            gui_color(gui_pen, n + GUI_BACK);
            cairo_fill(gui_pen);
        }
    }
    if (kind == GUI_IMAGE) gui_image(n, b, open);
    if (open) {
        double edge = n[GUI_EDGE_W];
        if (edge > 0) {
            gui_path(gui_pen, x - edge / 2, y - edge / 2, w + edge, h + edge, r > 0 ? r + edge / 2 : 0);
            gui_color(gui_pen, n + GUI_EDGE);
            cairo_set_line_width(gui_pen, edge);
            cairo_set_line_join(gui_pen, r > 0 ? CAIRO_LINE_JOIN_ROUND : CAIRO_LINE_JOIN_MITER);
            cairo_stroke(gui_pen);
            cairo_set_line_join(gui_pen, CAIRO_LINE_JOIN_ROUND);
        }
        if (kind != GUI_IMAGE && bytes) gui_text(n, text, bytes);
    }
    cairo_restore(gui_pen);
}

// Where the files of the pictures are, one for each number.
char *bs_gui_assets(void) {
    const char *own = g_getenv("BLOODSTUDIO_ASSETS");
    if (own && *own) return g_strdup(own);
    return g_build_filename(g_get_home_dir(), ".cache", "blood-studio", "assets", NULL);
}

// The format is in PlayGui.picture. No bytes: nothing changed.
void bs_gui_draw(const uint8_t *data, size_t size) {
    GuiBytes b = {data, size, false};
    if (!size) return;
    int w = (int)gui_whole(&b), h = (int)gui_whole(&b);
    if (!gui_open(w, h)) return;
    float n[GUI_NUMBERS];
    for (uint32_t pictures = gui_whole(&b); pictures && !b.bad; pictures--) {
        uint32_t number = gui_whole(&b), pw = gui_whole(&b), ph = gui_whole(&b);
        size_t bytes = (size_t)pw * ph * 4;
        if (b.bad || pw > 4096 || ph > 4096 || bytes > b.left) { b.bad = true; break; }
        gui_store(number, pw, ph, b.at);
        b.at += bytes; b.left -= bytes;
    }
    for (uint32_t areas = gui_whole(&b); areas && !b.bad; areas--) {
        gui_numbers(&b, n, 4);
        gui_begin(n);
        for (uint32_t items = gui_whole(&b); items && !b.bad; items--) {
            uint32_t kind = gui_whole(&b);
            gui_numbers(&b, n, GUI_NUMBERS);
            uint32_t bytes = gui_whole(&b);
            if (b.bad || bytes > b.left || bytes > 1 << 20) { b.bad = true; break; }
            const char *text = (const char *)b.at;
            b.at += bytes; b.left -= bytes;
            gui_item(kind, n, text, (int)bytes, &b);
        }
    }
    gui_end();
    // The element that a click would reach.
    bool over = gui_whole(&b) == 1;
    if (over) gui_numbers(&b, gui_hover, GUI_NUMBERS);
    over = over && !b.bad;
    if (gui_view && over != gui_hovered) gtk_widget_set_cursor_from_name(gui_view, over ? "pointer" : NULL);
    gui_hovered = over;
}
// Puts the layer, then the mark of the pointer, over the 3D picture.
void bs_gui_over(cairo_t *cr) {
    if (!gui_layer) return;
    cairo_save(cr);
    cairo_set_source_surface(cr, gui_layer, 0, 0);
    cairo_paint(cr);
    if (gui_hovered) {
        const float *n = gui_hover;
        cairo_rectangle(cr, n[GUI_CLIP_X], n[GUI_CLIP_Y], n[GUI_CLIP_W], n[GUI_CLIP_H]);
        cairo_clip(cr);
        gui_path(cr, n[GUI_X], n[GUI_Y], n[GUI_W], n[GUI_H], n[GUI_RADIUS]);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.14);
        cairo_fill(cr);
        gui_path(cr, n[GUI_X] + 1, n[GUI_Y] + 1, n[GUI_W] - 2, n[GUI_H] - 2, n[GUI_RADIUS] - 1);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.9);
        cairo_set_line_width(cr, 2);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}
