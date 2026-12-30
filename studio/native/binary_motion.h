// SPDX-License-Identifier: GPL-3.0-only
// One input accumulator per dock. GTK drag offsets are absolute since
// button-down. Blood Camera.orbit consumes relative logical pixels.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

enum { BS_ORBIT=101, BS_FOCUS=102, BS_FULL=103, BS_CONTENT=104 };
typedef struct {
    double last_x, last_y, dx, dy;
    int32_t command;
} BsBinaryMotion;

static inline void bs_motion_begin(BsBinaryMotion *m) {
    m->last_x=m->last_y=0;
}

static inline void bs_motion_offset(BsBinaryMotion *m, double x, double y) {
    if (!isfinite(x) || !isfinite(y) || fabs(x)>1e7 || fabs(y)>1e7) return;
    m->dx+=x-m->last_x;
    m->dy+=y-m->last_y;
    m->last_x=x;
    m->last_y=y;
}

static inline void bs_motion_request(BsBinaryMotion *m, int32_t cmd) {
    if (cmd!=BS_FOCUS && cmd!=BS_FULL && cmd!=BS_CONTENT) return;
    if (cmd!=BS_FOCUS) m->dx=m->dy=0;
    m->command=cmd;
}

static inline bool bs_motion_pending(const BsBinaryMotion *m) {
    return m->command || m->dx || m->dy;
}

static inline int32_t bs_motion_poll(BsBinaryMotion *m, float *x, float *y) {
    *x=*y=0;
    if (m->command) {
        int32_t cmd=m->command;
        m->command=0;
        return cmd;
    }
    if (!m->dx && !m->dy) return 0;
    *x=(float)m->dx;
    *y=(float)m->dy;
    m->dx=m->dy=0;
    return BS_ORBIT;
}
