// SPDX-License-Identifier: GPL-3.0-only
// Draw the Blood camera polygons, preserving selection outlines.
#pragma once
#include "depth_clip.h"
#include <string.h>

// The parts of a large place are one picture, made by live.blood in the shape
// of the view.
static cairo_surface_t *bs_picture;
static int bs_picture_w, bs_picture_h;
void bs_binary_picture(const uint8_t *pixels, size_t n);
void bs_binary_picture(const uint8_t *pixels, size_t n) {
    int w=bs_picture_w, h=bs_picture_h;
    bs_fill=1;
    if (!n || n!=(size_t)w*(size_t)h*4) {
        if (bs_picture) cairo_surface_destroy(bs_picture);
        bs_picture=NULL;
        return;
    }
    if (bs_picture && (cairo_image_surface_get_width(bs_picture)!=w || cairo_image_surface_get_height(bs_picture)!=h)) {
        cairo_surface_destroy(bs_picture);
        bs_picture=NULL;
    }
    if (!bs_picture) bs_picture=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
    unsigned char *to=cairo_image_surface_get_data(bs_picture);
    if (!to) return;
    cairo_surface_flush(bs_picture);
    int stride=cairo_image_surface_get_stride(bs_picture);
    for (int y=0; y<h; ++y)
        memcpy(to+(size_t)y*(size_t)stride,pixels+(size_t)y*(size_t)w*4,(size_t)w*4);
    cairo_surface_mark_dirty(bs_picture);
}

static inline void bs_binary_paint(cairo_t *cr, BsBinaryFit fit, const BsBinaryFace *faces,
                                   size_t n, const BsBinaryStyle *styles, size_t count) {
    cairo_save(cr);
    cairo_set_source_rgb(cr,0.10,0.11,0.13);
    cairo_paint(cr);
    if (fit.scale <= 0) { cairo_restore(cr); return; }
    cairo_translate(cr,fit.x,fit.y);
    cairo_scale(cr,fit.scale,fit.scale);
    if (!bs_fill) {
        cairo_rectangle(cr,0,0,640,480);
        cairo_clip(cr);
    }
    cairo_pattern_t *sky = cairo_pattern_create_linear(0,0,0,480);
    cairo_pattern_add_color_stop_rgb(sky,0,0.55,0.72,0.76);
    cairo_pattern_add_color_stop_rgb(sky,1,0.39,0.55,0.60);
    cairo_set_source(cr,sky);
    cairo_paint(cr);
    cairo_pattern_destroy(sky);
    if (bs_picture) {
        cairo_save(cr);
        // The 4:3 field is whole in the picture, and in its middle.
        double pw=cairo_image_surface_get_width(bs_picture), ph=cairo_image_surface_get_height(bs_picture);
        double k=640.0/pw>480.0/ph ? 640.0/pw : 480.0/ph;
        cairo_translate(cr,320-pw*k/2,240-ph*k/2);
        cairo_scale(cr,k,k);
        cairo_set_source_surface(cr,bs_picture,0,0);
        cairo_paint(cr);
        cairo_restore(cr);
    }
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    // Bound the extra work on dense imports. Larger previews keep the
    // existing painter. Picking always tests all supplied faces.
    BsDepthPlane planes[BS_MAX_PLANES];
    if (n<=BS_MAX_PLANES)
        for (size_t i=0; i<n; ++i) planes[i]=bs_binary_plane(&faces[i]);
    for (size_t i=0; i<n; i++) {
        const BsBinaryFace *f = &faces[i];
        const BsBinaryStyle *style = styles && f->index<count ? &styles[f->index] : NULL;
        int selected = style && style->selected;
        // Keep the stored value intact. Only clamp for display. Selection
        // outlines remain visible even for invisible parts chosen in Explorer.
        double t = style ? style->transparency : 0;
        double alpha = t >= 1 ? 0 : (t > 0 ? 1 - t : 1);
        if ((!alpha || bs_picture) && !selected) continue;
        if (bs_picture) alpha=0; // Only the outline is missing.
        if (n<=BS_MAX_PLANES) {
            cairo_save(cr);
            for (size_t j=0; planes[i].near_z>0 && j<i; ++j) {
                uint64_t row=faces[j].index;
                if (row==f->index || (styles && row<count && styles[row].transparency>0)) continue;
                if (bs_fill) {
                    // Keep what is around the field too: with these two, the
                    // even-odd rule counts it as inside.
                    cairo_new_path(cr);
                    cairo_rectangle(cr,-1e4,-1e4,2e4,2e4);
                    cairo_rectangle(cr,0,0,640,480);
                }
                bs_binary_occlude(cr,&faces[j],planes[j],planes[i],640,480);
                if (bs_fill) cairo_new_path(cr);
            }
        }
        cairo_move_to(cr,f->xy[0],f->xy[1]);
        for (int j=2; j<8; j+=2) cairo_line_to(cr,f->xy[j],f->xy[j+1]);
        cairo_close_path(cr);
        if (alpha > 0) {
            double light = f->shade;
            if (style && style->rgb>=0) {
                uint32_t rgb = (uint32_t)style->rgb;
                cairo_set_source_rgba(cr,((rgb>>16)&255)*light/255,
                                      ((rgb>>8)&255)*light/255,(rgb&255)*light/255,alpha);
            } else cairo_set_source_rgba(cr,0.75*light,0.80*light,0.84*light,alpha);
            cairo_fill_preserve(cr);
        }
        if (selected) cairo_set_source_rgb(cr,0,0.72,1);
        else cairo_set_source_rgba(cr,0.12,0.18,0.25,0.35*alpha);
        cairo_set_line_width(cr,(selected ? 2 : 0.6)/fit.scale);
        cairo_stroke(cr);
        if (n<=BS_MAX_PLANES) cairo_restore(cr);
    }
    cairo_restore(cr);
}
