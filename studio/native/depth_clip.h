// SPDX-License-Identifier: GPL-3.0-only
// Shared by the native scene and the read-only binary viewport.
#pragma once
#include <cairo.h>
#include "binary_faces.h"

enum { BS_MAX_PLANES=256 };

// A box face is planar. In screen space its reciprocal depth is affine.
// Correct painter-order inversions by removing the nearer portion of each
// earlier opaque face from the current clip, without allocating a pixel grid.
typedef struct {
    double x, y, c;
    float left, right, top, bottom, near_z, far_z;
} BsDepthPlane;

static inline BsDepthPlane bs_binary_plane(const BsBinaryFace *f) {
    const float *p = f->xy, *z = f->inv_z;
    BsDepthPlane plane = {.left=p[0],.right=p[0],.top=p[1],.bottom=p[1],
                          .near_z=z[0],.far_z=z[0]};
    for (int i=0; i<4; ++i) {
        float x=p[2*i], y=p[2*i+1];
        if (!isfinite(x) || !isfinite(y) || !isfinite(z[i]) || z[i]<=0)
            return (BsDepthPlane){0};
        if (x<plane.left) plane.left=x;
        if (x>plane.right) plane.right=x;
        if (y<plane.top) plane.top=y;
        if (y>plane.bottom) plane.bottom=y;
        if (z[i]>plane.near_z) plane.near_z=z[i];
        if (z[i]<plane.far_z) plane.far_z=z[i];
    }
    // Use the larger projected triangle for a stable slope on clipped faces.
    double best=0;
    for (int i=1;i<=2;++i) {
        double ax=(double)p[i*2]-p[0], ay=(double)p[i*2+1]-p[1];
        double bx=(double)p[i*2+2]-p[0], by=(double)p[i*2+3]-p[1];
        double area=ax*by-ay*bx;
        if (fabs(area)<=best) continue;
        best=fabs(area);
        double da=(double)z[i]-z[0], db=(double)z[i+1]-z[0];
        plane.x=(da*by-db*ay)/area;
        plane.y=(db*ax-da*bx)/area;
        plane.c=z[0]-plane.x*p[0]-plane.y*p[1];
    }
    return best>1e-8 ? plane : (BsDepthPlane){0};
}

typedef struct { double x,y; } BsClipVertex;

static inline void bs_binary_occlude(cairo_t *cr, const BsBinaryFace *front,
                                     BsDepthPlane a, BsDepthPlane b,
                                     double width, double height) {
    if (a.near_z<=b.far_z || a.right<=b.left || a.left>=b.right ||
        a.bottom<=b.top || a.top>=b.bottom) return;
    BsClipVertex out[8];
    int n=0;
    BsClipVertex prev={front->xy[6],front->xy[7]};
    double dx=a.x-b.x, dy=a.y-b.y, dc=a.c-b.c;
    double before=dx*prev.x+dy*prev.y+dc;
    for (int i=0;i<8;i+=2) {
        BsClipVertex p={front->xy[i],front->xy[i+1]};
        double now=dx*p.x+dy*p.y+dc;
        if ((now>0)!=(before>0)) {
            double t=before/(before-now);
            out[n++]=(BsClipVertex){prev.x+t*(p.x-prev.x),prev.y+t*(p.y-prev.y)};
        }
        if (now>0) out[n++]=p;
        prev=p;
        before=now;
    }
    if (n<3) return;
    cairo_rectangle(cr,0,0,width,height);
    cairo_move_to(cr,out[0].x,out[0].y);
    for (int i=1;i<n;++i) cairo_line_to(cr,out[i].x,out[i].y);
    cairo_close_path(cr);
    cairo_set_fill_rule(cr,CAIRO_FILL_RULE_EVEN_ODD);
    cairo_clip(cr);
    cairo_set_fill_rule(cr,CAIRO_FILL_RULE_WINDING);
}

// One pass through a frame of opaque editable faces. Never keep
// pointers to the Blood scene or use a partial list on large scenes.
typedef struct {
    BsDepthPlane planes[BS_MAX_PLANES];
    BsBinaryFace faces[BS_MAX_PLANES];
    size_t count;
} BsDepthFrame;

static inline void bs_clip_edit_face(cairo_t *cr, BsDepthFrame *frame,
                                     BsBinaryFace face, double width, double height) {
    if (frame->count>=BS_MAX_PLANES) return;
    size_t i=frame->count++;
    frame->faces[i]=face;
    frame->planes[i]=bs_binary_plane(&face);
    if (!frame->planes[i].near_z) return;
    for (size_t j=0;j<i;++j) {
        if (frame->faces[j].index==face.index) continue;
        bs_binary_occlude(cr,&frame->faces[j],frame->planes[j],frame->planes[i],width,height);
    }
}
