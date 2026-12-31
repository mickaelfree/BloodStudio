// SPDX-License-Identifier: GPL-3.0-only
// Draw the Blood camera polygons, preserving selection outlines.
#pragma once
#include "depth_clip.h"
#include <string.h>

// The parts of a large place are one picture, made by live.blood. Its shape is
// the one of the view, 640 by 480, with twice the points.
enum { BS_PICTURE_W=1280, BS_PICTURE_H=960 };
static cairo_surface_t *bs_picture;
void bs_binary_picture(const uint8_t *pixels, size_t n);
void bs_binary_picture(const uint8_t *pixels, size_t n) {
    if (n!=(size_t)BS_PICTURE_W*BS_PICTURE_H*4) {
        if (bs_picture) cairo_surface_destroy(bs_picture);
        bs_picture=NULL;
        return;
    }
    if (!bs_picture) bs_picture=cairo_image_surface_create(CAIRO_FORMAT_RGB24,BS_PICTURE_W,BS_PICTURE_H);
    unsigned char *to=cairo_image_surface_get_data(bs_picture);
    if (!to) return;
    cairo_surface_flush(bs_picture);
    int stride=cairo_image_surface_get_stride(bs_picture);
    for (int y=0; y<BS_PICTURE_H; ++y)
        memcpy(to+(size_t)y*(size_t)stride,pixels+(size_t)y*BS_PICTURE_W*4,(size_t)BS_PICTURE_W*4);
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
    cairo_rectangle(cr,0,0,640,480);
    cairo_clip(cr);
    cairo_pattern_t *sky = cairo_pattern_create_linear(0,0,0,480);
    cairo_pattern_add_color_stop_rgb(sky,0,0.55,0.72,0.76);
    cairo_pattern_add_color_stop_rgb(sky,1,0.39,0.55,0.60);
    cairo_set_source(cr,sky);
    cairo_paint(cr);
    cairo_pattern_destroy(sky);
    if (bs_picture) {
        cairo_save(cr);
        cairo_scale(cr,640.0/BS_PICTURE_W,480.0/BS_PICTURE_H);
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
                bs_binary_occlude(cr,&faces[j],planes[j],planes[i],640,480);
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
