// SPDX-License-Identifier: GPL-3.0-only
// One bounded FIFO per dock. GTK drag offsets are absolute since button-down.
// The Blood camera consumes logical pixel deltas and signed wheel notches.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

enum { BS_ORBIT=101, BS_FOCUS=102, BS_FULL=103, BS_CONTENT=104,
       BS_PAN=106, BS_WHEEL=107, BS_FINE_WHEEL=108 };
enum { BS_MOTION_CAPACITY=64 };

typedef struct { double x, y; } BsDragOrigin;
typedef struct { int32_t cmd; double dx, dy; float px, py; } BsCameraInput;
typedef struct {
    BsDragOrigin orbit, pan;
    BsCameraInput events[BS_MOTION_CAPACITY];
    unsigned head, count;
} BsBinaryMotion;

static inline BsCameraInput *bs_motion_at(BsBinaryMotion *m, unsigned index) {
    return &m->events[(m->head+index)%BS_MOTION_CAPACITY];
}

// On overflow, preserve queued events and drop the incoming sample. Advance
// the drag origin even then, so no stale delta leaks across a camera change.
static inline void bs_motion_push(BsBinaryMotion *m, BsCameraInput input) {
    if (m->count==BS_MOTION_CAPACITY) return;
    *bs_motion_at(m,m->count)=input;
    ++m->count;
}

static inline void bs_drag_offset(BsBinaryMotion *m, BsDragOrigin *last,
                                  int32_t cmd, double x, double y) {
    if (!isfinite(x) || !isfinite(y) || fabs(x)>1e7 || fabs(y)>1e7) return;
    double dx=x-last->x, dy=y-last->y;
    *last=(BsDragOrigin){x,y};
    if (!dx && !dy) return;
    if (m->count) {
        BsCameraInput *tail=bs_motion_at(m,m->count-1);
        // Keep pitch reversals separate. The first delta may reach a pole.
        if (tail->cmd==cmd && (cmd==BS_PAN || tail->dy*dy>=0)) {
            // Even a round trip changes Orbit to Fly on its first pan.
            if (cmd==BS_PAN && tail->dx==-dx && tail->dy==-dy) {
                bs_motion_push(m,(BsCameraInput){cmd,dx,dy,320,240});
                return;
            }
            tail->dx+=dx;
            tail->dy+=dy;
            if (!tail->dx && !tail->dy) --m->count;
            return;
        }
    }
    bs_motion_push(m,(BsCameraInput){cmd,dx,dy,320,240});
}

static inline void bs_motion_begin(BsBinaryMotion *m) {
    m->orbit=(BsDragOrigin){0,0};
}

static inline void bs_motion_offset(BsBinaryMotion *m, double x, double y) {
    bs_drag_offset(m,&m->orbit,BS_ORBIT,x,y);
}

static inline void bs_pan_begin(BsBinaryMotion *m) {
    m->pan=(BsDragOrigin){0,0};
}

static inline void bs_pan_offset(BsBinaryMotion *m, double x, double y) {
    bs_drag_offset(m,&m->pan,BS_PAN,x,y);
}

static inline void bs_motion_wheel_at(BsBinaryMotion *m, double notches, bool shift,
                                      double px, double py) {
    // Each event is capped against the CURRENT distance by Camera.orbit_wheel.
    // Even two consecutive identical notches cannot be collapsed into one.
    if (!isfinite(notches) || !notches || fabs(notches)>1e7) return;
    if (!(px>=0 && px<640 && py>=0 && py<480)) { px=320; py=240; }
    bs_motion_push(m,(BsCameraInput){shift ? BS_FINE_WHEEL : BS_WHEEL,
                                    0,notches,(float)px,(float)py});
}

static inline void bs_motion_wheel(BsBinaryMotion *m, double notches, bool shift) {
    bs_motion_wheel_at(m,notches,shift,320,240);
}

static inline void bs_motion_request(BsBinaryMotion *m, int32_t cmd) {
    if (cmd==BS_FULL || cmd==BS_CONTENT) {
        // Reset supersedes all pending camera changes. Keep drag origins so
        // continuing a held gesture moves only by the distance since reset.
        m->count=0;
    } else if (cmd==BS_FOCUS) {
        // The dock owns a single selection mask. Replace a pending focus
        // with the latest one in gesture order, leaving other inputs intact.
        for (unsigned i=0;i<m->count;++i) {
            if (bs_motion_at(m,i)->cmd!=BS_FOCUS) continue;
            for (;i+1<m->count;++i) *bs_motion_at(m,i)=*bs_motion_at(m,i+1);
            --m->count;
            break;
        }
        // At saturation, sacrifice the newest motion for explicit framing.
        if (m->count==BS_MOTION_CAPACITY) --m->count;
    } else return;
    bs_motion_push(m,(BsCameraInput){cmd,0,0,320,240});
}

static inline bool bs_motion_pending(const BsBinaryMotion *m) {
    return m->count!=0;
}

static inline int32_t bs_motion_poll_at(BsBinaryMotion *m, float *x, float *y,
                                        float *px, float *py) {
    *px=320; *py=240;
    *x=*y=0;
    if (!m->count) return 0;
    BsCameraInput event=m->events[m->head];
    m->head=(m->head+1)%BS_MOTION_CAPACITY;
    --m->count;
    *x=(float)event.dx;
    *y=(float)event.dy;
    *px=event.px;
    *py=event.py;
    return event.cmd;
}

static inline int32_t bs_motion_poll(BsBinaryMotion *m, float *x, float *y) {
    float px,py;
    return bs_motion_poll_at(m,x,y,&px,&py);
}
