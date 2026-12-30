# SPDX-License-Identifier: GPL-3.0-only
"""Test the GTK adapter with synthetic event, surface and widget coordinates."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

NATIVE = Path(__file__).resolve().parents[1] / "studio/native"
MOCK = r"""
#include <assert.h>
#include <stddef.h>
typedef struct { float x,y; } graphene_point_t;
typedef struct { double x,y; int surface,position; } GdkEvent;
typedef struct { int offset,transform; } GtkWidget, GtkNative;
typedef struct { int unit,state; GtkWidget *canvas; GdkEvent *event; } GtkEventControllerScroll, GtkEventController;
#define GDK_SCROLL_UNIT_SURFACE 1
#define GDK_SHIFT_MASK 2
#define GTK_EVENT_CONTROLLER(c) (c)
#define GTK_WIDGET(w) (w)
#define GRAPHENE_POINT_INIT(x,y) ((graphene_point_t){x,y})
#define gtk_event_controller_scroll_get_unit(c) ((c)->unit)
#define gtk_event_controller_get_current_event_state(c) ((c)->state)
#define gtk_event_controller_get_widget(c) ((c)->canvas)
#define gtk_widget_get_native(w) (w)
#define gtk_event_controller_get_current_event(c) ((c)->event)
#define gdk_event_get_surface(e) ((e)->surface)
#define gtk_native_get_surface(n) 9
#define gtk_native_get_surface_transform(n,x,y) (*(x)=3,*(y)=7)
static int gdk_event_get_position(GdkEvent *e,double *x,double *y) {
    *x=e->x; *y=e->y; return e->position;
}
static int gtk_widget_compute_point(GtkWidget *n,GtkWidget *w,const graphene_point_t *from,graphene_point_t *to) {
    to->x=from->x-w->offset; to->y=from->y-2*w->offset;
    return n->transform;
}
#include "camera_input.h"
"""
HARNESS = MOCK + r"""
#include "binary_motion.h"
int main(void) {
    assert(!bs_wheel_notches(NAN,0) && !bs_wheel_notches(INFINITY,1));
    assert(!bs_wheel_notches(1e8,1) && !bs_wheel_notches(0,0));
    assert(bs_wheel_notches(-1,0)==1 && bs_wheel_notches(10,1)==-0.25);
    GtkWidget canvas={30,1};
    GdkEvent event={283,407,9,1};
    GtkEventControllerScroll c={1,2,&canvas,&event};
    BsWheel w=bs_wheel_input(&c,-20,640,480,50,40,2);
    assert(w.fine && w.notches==0.5 && w.x==100 && w.y==150);
    BsBinaryMotion queue={0};
    bs_motion_wheel_at(&queue,w.notches,w.fine,w.x,w.y);
    c.unit=0; c.state=0; event.x=33; event.y=67;
    w=bs_wheel_input(&c,1,640,480,0,0,1);
    assert(!w.fine && w.notches==-1 && w.x==0 && w.y==0);
    bs_motion_wheel_at(&queue,w.notches,w.fine,w.x,w.y);
    float x,y,u,v;
    assert(bs_motion_poll_at(&queue,&x,&y,&u,&v)==BS_FINE_WHEEL);
    assert(y==0.5 && u==100 && v==150);
    assert(bs_motion_poll_at(&queue,&x,&y,&u,&v)==BS_WHEEL);
    assert(y==-1 && u==0 && v==0);
    c.state=2;
    for (int i=0;i<8;i++) {
        canvas.transform=i!=0;
        c.event=i==1 ? NULL : &event;
        event=(GdkEvent){i==2 ? 673 : 33,i==3 ? 547 : 67,i==4 ? 8 : 9,i!=5};
        w=bs_wheel_input(&c,-1,640,480,i==6 ? 1 : 0,0,i==7 ? 0 : 1);
        assert(w.x==320 && w.y==240 && w.notches==1);
        if (i!=7) assert(w.fine);
    }
    w=bs_wheel_input(NULL,-1,920,600,0,0,1);
    assert(w.x==460 && w.y==300 && !w.fine && w.notches==1);
}
"""


class WheelInput(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"), "requires a C17 compiler")
    def test_surface_to_viewport(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "wheel"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-O2",
                            "-I", NATIVE, "-x", "c", "-", "-o", exe], input=HARNESS,
                           text=True, check=True)
            subprocess.run([exe], check=True)


if __name__ == "__main__":
    unittest.main()
