// SPDX-License-Identifier: GPL-3.0-only
// Blood links the C files of the program, not those of its libraries. Besides
// them, one call: the screen of the player, drawn on a picture by paint.h.
#include "../render/gl.c"
#include "../panels/paint.h"

int32_t bs_film_paint(const uint8_t *packet, size_t size, uint8_t *pixels, size_t room, int32_t w, int32_t h, float kx, float ky) {
    if (size < 8 || w < 1 || h < 1 || room < (size_t)w * (size_t)h * 4 || !(kx > 0) || !(ky > 0)) return 0;
    cairo_surface_t *to = cairo_image_surface_create_for_data(pixels, CAIRO_FORMAT_ARGB32, w, h, w * 4);
    bool good = cairo_surface_status(to) == CAIRO_STATUS_SUCCESS;
    if (good) {
        GuiBytes b = { packet + 8, size - 8, false };
        gui_areas(&b, to, kx, ky);
        cairo_surface_flush(to);
        good = !b.bad;
    }
    cairo_surface_destroy(to);
    return good;
}
