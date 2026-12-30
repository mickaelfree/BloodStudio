// SPDX-License-Identifier: GPL-3.0-only
// Screen overlay only. The axes never enter the face list or the picker.
#pragma once
#include <cairo.h>
#include "binary_faces.h"

// xy contains origin, X, Y, Z in the Blood camera's 640 x 480 view.
// Each bit indicates whether the corresponding point could be projected.
static inline void bs_attachment_axes(cairo_t *cr, BsBinaryFit fit,
                                      const float xy[8], unsigned valid) {
    if (!cr || !xy || !(valid & 1u) || !(fit.scale > 0) || !isfinite(fit.scale) ||
        !isfinite(fit.x) || !isfinite(fit.y) || !(xy[0] >= 0 && xy[0] < 640) ||
        !(xy[1] >= 0 && xy[1] < 480)) return;
    double width = fit.scale * 640, height = fit.scale * 480;
    // Keep untrusted projections away from Cairo's fixed point limits.
    if (width < 1 || height < 1 || fabs(fit.x) + width > 1048576 ||
        fabs(fit.y) + height > 1048576) return;
    double x = fit.x + xy[0] * fit.scale, y = fit.y + xy[1] * fit.scale;
    static const unsigned colors[] = {0xef4157, 0x48e485, 0x325ef8};

    // cairo_save does not preserve the current path. Isolate the clip from
    // pending geometry and restore that path in the caller's coordinates.
    cairo_path_t *prior = cairo_has_current_point(cr) ? cairo_copy_path(cr) : NULL;
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_rectangle(cr, fit.x, fit.y, width, height);
    cairo_clip(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_dash(cr, NULL, 0, 0);
    for (unsigned i = 0; i < 3; ++i) {
        if (!(valid & (2u << i))) continue;
        double u = xy[2 + 2*i], v = xy[3 + 2*i];
        if (!isfinite(u) || !isfinite(v)) continue;
        double dx = u - xy[0], dy = v - xy[1];
        // Clip the segment along its direction, including very distant
        // endpoints. Clamping X and Y independently would change its angle.
        double t = 1;
        if (u < 0) t = -xy[0] / dx;
        else if (u > 640) t = (640.0 - xy[0]) / dx;
        if (v < 0 || v > 480) {
            double ty = ((v < 0 ? 0.0 : 480.0) - xy[1]) / dy;
            if (ty < t) t = ty;
        }
        cairo_move_to(cr, x, y);
        cairo_line_to(cr, x + dx*t*fit.scale, y + dy*t*fit.scale);
        cairo_set_source_rgb(cr, 0.04, 0.06, 0.10);
        cairo_set_line_width(cr, 5);
        cairo_stroke_preserve(cr);
        unsigned rgb = colors[i];
        cairo_set_source_rgb(cr, (rgb >> 16)/255., ((rgb >> 8)&255)/255., (rgb&255)/255.);
        cairo_set_line_width(cr, 3);
        cairo_stroke(cr);
    }
    cairo_arc(cr, x, y, 5, 0, 6.283185307179586);
    cairo_set_source_rgb(cr, 1, 0.59, 0.08);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.04, 0.06, 0.10);
    cairo_set_line_width(cr, 2);
    cairo_stroke(cr);
    cairo_restore(cr);
    if (prior) {
        cairo_append_path(cr, prior);
        cairo_path_destroy(prior);
    }
}

// A straight, non-pickable guide for a selected binary constraint. Colours
// follow the fallback selection palette in Rustudio src/viewport.rs at
// a00f0eb849499ad604bdab700d1cd259e004e2df. No length or force is inferred.
static inline int bs_link_clip(double origin, double delta, double high,
                               double *lo, double *hi) {
    if (!delta) return origin>=0 && origin<=high;
    double enter=-origin/delta, leave=(high-origin)/delta;
    if (enter>leave) { double t=enter; enter=leave; leave=t; }
    if (enter>*lo) *lo=enter;
    if (leave<*hi) *hi=leave;
    return *lo<=*hi;
}

static inline void bs_attachment_link(cairo_t *cr, BsBinaryFit fit,
                                      const float xy[4], unsigned valid, int animation) {
    if (!cr || !xy || !(valid&3) || !isfinite(fit.scale) || fit.scale<=0 ||
        !isfinite(fit.x) || !isfinite(fit.y)) return;
    double width=640*fit.scale, height=480*fit.scale;
    if (width<1 || height<1 || fabs(fit.x)+width>1048576 ||
        fabs(fit.y)+height>1048576) return;
    for (unsigned i=0;i<2;++i) {
        if (!(valid & (1u<<i))) continue;
        // Beyond this range an f32 has already lost sub-viewport detail.
        if (!(fabs(xy[2*i])<=1e9) || !(fabs(xy[2*i+1])<=1e9)) valid &= ~(1u<<i);
    }
    if (!(valid&3)) return;
    cairo_path_t *prior=cairo_has_current_point(cr) ? cairo_copy_path(cr) : NULL;
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_rectangle(cr,fit.x,fit.y,width,height);
    cairo_clip(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_OVER);
    cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
    cairo_set_dash(cr,NULL,0,0);
    if ((valid&3)==3) {
        double x=xy[0], y=xy[1], dx=xy[2]-x, dy=xy[3]-y, lo=0, hi=1;
        if (bs_link_clip(x,dx,640,&lo,&hi) && bs_link_clip(y,dy,480,&lo,&hi)) {
            cairo_move_to(cr,fit.x+(x+lo*dx)*fit.scale,fit.y+(y+lo*dy)*fit.scale);
            cairo_line_to(cr,fit.x+(x+hi*dx)*fit.scale,fit.y+(y+hi*dy)*fit.scale);
            cairo_set_source_rgb(cr,0.04,0.06,0.10);
            cairo_set_line_width(cr,5);
            cairo_stroke_preserve(cr);
            if (animation) cairo_set_source_rgb(cr,0.20,0.85,0.90);
            else cairo_set_source_rgb(cr,0.95,0.78,0.20);
            cairo_set_line_width(cr,3);
            cairo_stroke(cr);
        }
    }
    for (unsigned i=0;i<2;++i) {
        if (!(valid & (1u<<i))) continue;
        double x=xy[2*i], y=xy[2*i+1];
        if (x<0 || x>=640 || y<0 || y>=480) continue;
        cairo_arc(cr,fit.x+x*fit.scale,fit.y+y*fit.scale,5,0,6.283185307179586);
        if (i) cairo_set_source_rgb(cr,0.2,0.85,0.9);
        else cairo_set_source_rgb(cr,1,0.59,0.08);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr,0.04,0.06,0.10);
        cairo_set_line_width(cr,2);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
    if (prior) {
        cairo_append_path(cr,prior);
        cairo_path_destroy(prior);
    }
}
