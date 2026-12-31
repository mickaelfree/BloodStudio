// SPDX-License-Identifier: GPL-3.0-only
// Projected by scene.Camera.oriented_faces in Blood. Keep the original row
// index when Explorer filtering or pagination changes the visible rows.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t index;
    float xy[8];
    float shade;
    float inv_z[4]; // Camera-space reciprocal depth after near-plane clipping.
} BsBinaryFace;

typedef struct {
    double x, y, scale;
} BsBinaryFit;

typedef struct {
    int32_t rgb;
    uint8_t selected, locked;
    double transparency;
} BsBinaryStyle;

// Set by the window: the scene goes on beyond the 640 x 480 field, up to the
// edges of its widget. The fit keeps that field whole and in the middle.
static int bs_fill;

static inline BsBinaryFit bs_binary_fit(double width, double height) {
    if (!isfinite(width) || !isfinite(height) || width <= 0 || height <= 0)
        return (BsBinaryFit){0};
    double sx = width / 640.0, sy = height / 480.0;
    double scale = sx < sy ? sx : sy;
    return (BsBinaryFit){(width - 640.0 * scale) / 2, (height - 480.0 * scale) / 2, scale};
}

// Coordinates in the Blood camera's 640 x 480 projection. Match
// scene.hit_faces at shared edges after undoing the GTK viewport fit.
static inline double bs_binary_edge(const float *a, const float *b, double x, double y) {
    double dx = (double)b[0] - a[0], dy = (double)b[1] - a[1];
    double side = dx * (y - a[1]) - dy * (x - a[0]);
    return fabs(side) <= 1e-9 * (fabs(dx) + fabs(dy)) ? 0 : side;
}

// A perspective projection makes 1/z linear in screen space. A larger
// result is closer to the eye. Zero denotes a miss, including a flat
// triangle at the repeated vertex of a clipped face.
static inline double bs_binary_depth(const BsBinaryFace *face, double x, double y) {
    const float *v = face->xy, *z = face->inv_z;
    for (int i = 0; i < 4; ++i) {
        if (!isfinite(v[2*i]) || !isfinite(v[2*i+1]) ||
            !isfinite(z[i]) || z[i] <= 0) return 0;
    }
    // Split the projected convex quad along AC. Both windings are valid.
    for (int i = 1; i <= 2; ++i) {
        const float *b = v + 2*i, *c = b + 2;
        if (!bs_binary_edge(v,b,c[0],c[1])) continue;
        double wa = bs_binary_edge(b,c,x,y);
        double wb = bs_binary_edge(c,v,x,y);
        double wc = bs_binary_edge(v,b,x,y);
        double sum = wa + wb + wc;
        if ((wa >= 0 && wb >= 0 && wc >= 0 && sum > 0) ||
            (wa <= 0 && wb <= 0 && wc <= 0 && sum < 0)) {
            // Equal depths must remain equal across different silhouettes.
            if (z[0] == z[i] && z[0] == z[i+1]) return z[0];
            return (wa*z[0] + wb*z[i] + wc*z[i+1]) / sum;
        }
    }
    return 0;
}

static inline uint64_t bs_binary_pick(const BsBinaryFace *faces, size_t n,
                                      BsBinaryFit fit, double x, double y,
                                      const BsBinaryStyle *styles, size_t count) {
    if (!faces || !(fit.scale > 0) || !isfinite(fit.scale)) return UINT64_MAX;
    if (bs_fill) { if (!(x>=0 && y>=0 && x < 2*fit.x + 640*fit.scale && y < 2*fit.y + 480*fit.scale)) return UINT64_MAX; }
    else if (!(x >= fit.x && x < fit.x + 640 * fit.scale &&
          y >= fit.y && y < fit.y + 480 * fit.scale)) return UINT64_MAX;
    x = (x - fit.x) / fit.scale;
    y = (y - fit.y) / fit.scale;
    uint64_t hit = UINT64_MAX;
    double best = 0;
    // A strict comparison in reverse paint order preserves the last face
    // on an exact tie. Intersecting surfaces can change order per click.
    while (n) {
        const BsBinaryFace *face = &faces[--n];
        // Rustudio a00f0eb8 src/viewport.rs:824-845. Only Locked
        // excludes a part here, even when fully transparent or noncolliding.
        if (styles && face->index<count && styles[face->index].locked) continue;
        double depth = bs_binary_depth(face,x,y);
        if (depth > best) {
            best = depth;
            hit = face->index;
        }
    }
    return hit;
}
