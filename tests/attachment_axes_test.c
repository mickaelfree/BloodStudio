// SPDX-License-Identifier: GPL-3.0-only
#include "attachment_axes.h"
#include <assert.h>
#include <float.h>

static uint32_t pixel(cairo_surface_t *s, int x, int y) {
    cairo_surface_flush(s);
    unsigned char *p = cairo_image_surface_get_data(s) + y*cairo_image_surface_get_stride(s);
    return ((uint32_t *)p)[x] & 0xffffffu;
}

static void check_fit(int w, int h, unsigned mask) {
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
    cairo_t *cr = cairo_create(s);
    BsBinaryFit fit = bs_binary_fit(w,h);
    const float xy[] = {320,240, 420,240, 320,140, 220,240};
    int x = w/2, y = h/2;

    // Existing source, stroke, clipping and pending path survive the overlay.
    cairo_rectangle(cr, 0, 0, x+30, h);
    cairo_clip(cr);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_set_line_width(cr, 8);
    cairo_move_to(cr, 20, 10);
    cairo_line_to(cr, 20, 40);
    bs_attachment_axes(cr, fit, xy, mask);
    assert(cairo_get_line_width(cr) == 8);
    cairo_stroke(cr);
    assert(pixel(s,20,20) == 0xffffff);
    assert(pixel(s,x+31,y) == 0);
    uint32_t center = pixel(s,x,y);
    if (mask & 1) {
        assert((center>>16) == 255 && ((center>>8)&255) > 125 && (center&255) < 40);
    } else assert(center == 0);
    assert(pixel(s,x+20,y) == ((mask&3) == 3 ? 0xef4157u : 0));
    assert(pixel(s,x,y-20) == ((mask&5) == 5 ? 0x48e485u : 0));
    assert(pixel(s,x-20,y) == ((mask&9) == 9 ? 0x325ef8u : 0));
    assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(s);
}

static void check_limits(void) {
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 960, 480);
    cairo_t *cr = cairo_create(s);
    BsBinaryFit fit = bs_binary_fit(960,480);
    float xy[] = {20,240, -FLT_MAX,240, NAN,140, 120,INFINITY};
    bs_attachment_axes(cr, (BsBinaryFit){NAN,0,1}, xy, 15);
    bs_attachment_axes(cr, (BsBinaryFit){0,0,DBL_MAX}, xy, 15);
    bs_attachment_axes(cr, (BsBinaryFit){0}, xy, 15);
    bs_attachment_axes(cr, fit, NULL, 15);
    assert(pixel(s,20,240) == 0);
    xy[0] = -1;
    bs_attachment_axes(cr, fit, xy, 15);
    xy[0] = NAN;
    bs_attachment_axes(cr, fit, xy, 15);
    assert(pixel(s,160,240) == 0);
    xy[0] = 20;
    bs_attachment_axes(cr, fit, xy, 15);
    assert(pixel(s,159,240) == 0 && pixel(s,160,240) == 0xef4157);
    assert(pixel(s,180,220) == 0 && pixel(s,200,240) == 0);
    assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(s);
}

int main(void) {
    for (unsigned mask=0; mask<16; ++mask) {
        check_fit(960,480,mask);
        check_fit(320,400,mask);
        check_fit(1280,960,mask);
    }
    check_limits();
    return 0;
}
