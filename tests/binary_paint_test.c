// SPDX-License-Identifier: GPL-3.0-only
// Exercise the exact Cairo drawing path without a window or a game file.
#include <assert.h>
#include "binary_paint.h"

static uint32_t pixel(cairo_surface_t *surface, int x, int y) {
    cairo_surface_flush(surface);
    unsigned char *data = cairo_image_surface_get_data(surface);
    return ((uint32_t *)(data+y*cairo_image_surface_get_stride(surface)))[x] & 0xffffff;
}

static void check_blend(uint32_t actual, uint32_t front, uint32_t back, double transparency) {
    for (int shift=0; shift<24; shift+=8) {
        double expected = ((front>>shift)&255)*(1-transparency) +
                          ((back>>shift)&255)*transparency;
        // Cairo rounds source, alpha and destination to byte channels.
        assert(fabs(((actual>>shift)&255)-expected)<=2);
    }
}

static void check(int w,int h,double zoom) {
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
    assert(cairo_surface_status(surface)==CAIRO_STATUS_SUCCESS);
    cairo_t *cr = cairo_create(surface);
    BsBinaryFace faces[] = {
        {3, {-20,150, 660,150, 660,360, -20,360}, 0.4f},
        {2, {300,180, 400,240, 300,300, 200,240}, 1.0f}
    };
    BsBinaryFit fit = bs_binary_fit(w,h);
    fit.scale *= zoom;
    fit.x = w*0.5-320*fit.scale;
    fit.y = h*0.5-240*fit.scale;
    int x = w/2, y = h/2;
    int edge = (int)(fit.x + 400*fit.scale);
    bs_binary_paint(cr,fit,faces,2,NULL,0);
    uint32_t front = pixel(surface,x,y);
    uint32_t unselected = pixel(surface,edge-1,y);
    assert(bs_binary_pick(faces,2,fit,x,y,NULL,0)==2);
    bs_binary_paint(cr,fit,faces,1,NULL,0);
    uint32_t back = pixel(surface,x,y);
    assert(bs_binary_pick(faces,1,fit,x,y,NULL,0)==3);
    assert((back & 255)<(front & 255));
    BsBinaryStyle styles[] = {{.rgb=-1},{.rgb=-1},{.rgb=-1,.selected=1},{.rgb=-1}};
    bs_binary_paint(cr,fit,faces,2,styles,4);
    assert(pixel(surface,x,y)==front);
    assert(pixel(surface,edge-1,y)!=unselected);
    styles[2].transparency = 0.25;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    check_blend(pixel(surface,x,y),front,back,0.25);
    styles[2].transparency = 0;
    styles[2].rgb = 0xf0565b;
    styles[3].rgb = 0x0d69ac;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    uint32_t before = pixel(surface,x,(int)(fit.y+150*fit.scale));
    styles[3].selected = 1;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    assert(pixel(surface,x,y)==0xf0565b);
    assert(pixel(surface,x,(int)(fit.y+150*fit.scale))!=before);
    assert(pixel(surface,x,(int)(fit.y+165*fit.scale))!=back);

    // Sample the opaque background first, then draw the same diamond over it.
    bs_binary_paint(cr,fit,faces,1,styles,4);
    uint32_t base = pixel(surface,x,y);
    uint32_t base_edge = pixel(surface,edge-1,y);
    styles[2].selected = 0;
    styles[2].transparency = -0.5;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    assert(pixel(surface,x,y)==0xf0565b);
    styles[2].transparency = 0.75;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    check_blend(pixel(surface,x,y),0xf0565b,base,0.75);
    styles[2].transparency = 1;
    assert(bs_binary_pick(faces,2,fit,x,y,styles,4)==2);
    styles[2].locked = 1;
    assert(bs_binary_pick(faces,2,fit,x,y,styles,4)==3);
    bs_binary_paint(cr,fit,faces,2,styles,4);
    assert(pixel(surface,x,y)==base && pixel(surface,edge-1,y)==base_edge);
    styles[2].selected = 1;
    styles[2].transparency = 1.5;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    assert(pixel(surface,x,y)==base && pixel(surface,edge-1,y)!=base_edge);

    bs_binary_paint(cr,fit,faces,2,styles,2);
    assert(pixel(surface,x,y)==front);
    if (fit.x>10) {
        assert(pixel(surface,(int)fit.x-4,y)==pixel(surface,0,0));
        assert(bs_binary_pick(faces,2,fit,fit.x-4,y,styles,4)==UINT64_MAX);
    }

    // Black over black isolates the ordinary stroke from both fills.
    styles[2] = styles[3] = (BsBinaryStyle){0};
    bs_binary_paint(cr,fit,faces,2,styles,4);
    uint32_t stroke = pixel(surface,edge-1,y);
    assert((stroke&255)>4);
    styles[2].transparency = 0.5;
    bs_binary_paint(cr,fit,faces,2,styles,4);
    check_blend(pixel(surface,edge-1,y),stroke,0,0.5);
    assert(cairo_status(cr)==CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}

int main(void) {
    check(640,480,1);
    check(960,480,1);
    check(640,480,2);
    check(320,240,1);
    return 0;
}
