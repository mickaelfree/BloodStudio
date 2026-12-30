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
