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
} BsBinaryFace;

typedef struct {
    double x, y, scale;
} BsBinaryFit;

typedef struct {
    int32_t rgb;
    uint8_t selected, locked;
    double transparency;
} BsBinaryStyle;

static inline BsBinaryFit bs_binary_fit(double width, double height) {
    if (!isfinite(width) || !isfinite(height) || width <= 0 || height <= 0)
        return (BsBinaryFit){0};
    double sx = width / 640.0, sy = height / 480.0;
    double scale = sx < sy ? sx : sy;
    return (BsBinaryFit){(width - 640.0 * scale) / 2, (height - 480.0 * scale) / 2, scale};
}

// Invert the drawing transform and walk painter order backwards. As in
// scene.hit_faces, either winding is valid and an edge belongs to the face.
// Clipped triangles repeat their last vertex, so a zero edge is harmless.
static inline uint64_t bs_binary_pick(const BsBinaryFace *faces, size_t n,
                                      BsBinaryFit fit, double x, double y,
                                      const BsBinaryStyle *styles, size_t count) {
    if (!faces || !(fit.scale > 0) || !isfinite(fit.scale)) return UINT64_MAX;
    if (!(x >= fit.x && x < fit.x + 640 * fit.scale &&
          y >= fit.y && y < fit.y + 480 * fit.scale)) return UINT64_MAX;
    x = (x - fit.x) / fit.scale;
    y = (y - fit.y) / fit.scale;
    while (n) {
        const BsBinaryFace *face = &faces[--n];
        // Rustudio a00f0eb8 src/viewport.rs:824-845. Only Locked
        // excludes a part here, even when fully transparent or noncolliding.
        if (styles && face->index<count && styles[face->index].locked) continue;
        int side = 0;
        for (int i = 0; i < 8; i += 2) {
            int j = (i + 2) % 8;
            double ax = face->xy[i], ay = face->xy[i+1];
            double dx = face->xy[j] - ax, dy = face->xy[j+1] - ay;
            double cross = dx * (y - ay) - dy * (x - ax);
            // Allow subpixel roundoff when reversing the widget's scale.
            if (fabs(cross) <= 1e-9 * (fabs(dx) + fabs(dy))) continue;
            int sign = cross > 0 ? 1 : -1;
            if (!isfinite(cross) || (side && side != sign)) {
                side = 0;
                break;
            }
            side = sign;
        }
        // Every edge gave zero for a point or a collinear hit.
        if (side) return face->index;
    }
    return UINT64_MAX;
}
