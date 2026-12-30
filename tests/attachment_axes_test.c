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

static void check_link(int w,int h,unsigned mask,int animation) {
    cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
    cairo_t *cr=cairo_create(s);
    BsBinaryFit fit=bs_binary_fit(w,h);
    int x=w/2, y=h/2, d=(int)(120*fit.scale);
    const float xy[]={200,240,440,240};
    cairo_set_source_rgb(cr,1,1,1);
    cairo_set_line_width(cr,6);
    cairo_move_to(cr,15,12);
    cairo_line_to(cr,15,40);
    bs_attachment_link(cr,fit,xy,mask,animation);
    assert(cairo_get_line_width(cr)==6);
    cairo_stroke(cr);
    assert(pixel(s,15,20)==0xffffff);
    uint32_t middle=pixel(s,x,y);
    if (mask==3) {
        if (animation) assert((middle>>16)<60 && (middle&255)>220);
        else assert((middle>>16)>235 && (middle&255)<60);
    } else assert(!middle);
    assert((pixel(s,x-d,y)!=0)==!!(mask&1));
    assert((pixel(s,x+d,y)!=0)==!!(mask&2));
    assert(!pixel(s,x,y+12));
    assert(cairo_status(cr)==CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(s);
}

static void check_link_limits(void) {
    cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_RGB24,960,480);
    cairo_t *cr=cairo_create(s);
    BsBinaryFit fit=bs_binary_fit(960,480);
    const float xy[]={-5000,240,5000,240};
    bs_attachment_link(cr,fit,(float[]){NAN,240,FLT_MAX,240},3,0);
    bs_attachment_link(cr,(BsBinaryFit){0,0,DBL_MAX},xy,3,0);
    bs_attachment_link(cr,fit,(float[]){-50,240,-9,240},3,0);
    assert(!pixel(s,160,240) && !pixel(s,480,240));
    bs_attachment_link(cr,fit,xy,3,0);
    assert(!pixel(s,159,240) && pixel(s,160,240));
    assert(pixel(s,799,240) && !pixel(s,800,240));
    bs_attachment_link(cr,fit,(float[]){320,900,320,-100},3,0);
    assert(pixel(s,480,1) && pixel(s,480,479));
    bs_attachment_link(cr,fit,(float[]){12,12,12,12},3,0);
    assert(pixel(s,172,12));
    assert(cairo_status(cr)==CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(s);
}

int main(void) {
    for (unsigned mask=0;mask<4;mask++) {
        check_link(960,480,mask,0);
        check_link(320,400,mask,1);
        check_link(1280,960,mask,0);
    }
    check_link_limits();
    for (unsigned mask=0; mask<16; ++mask) {
        check_fit(960,480,mask);
        check_fit(320,400,mask);
        check_fit(1280,960,mask);
    }
    check_limits();
    return 0;
}
