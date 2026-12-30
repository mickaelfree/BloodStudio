# SPDX-License-Identifier: GPL-3.0-only
"""Run the actual C link bindings and framing commands with simulated widgets."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

NATIVE = Path(__file__).resolve().parents[1] / "studio/native"


def harness():
    src = (NATIVE / "binary.c").read_text()

    def block(start, end):
        offset = src.index(start)
        return src[offset:src.index(end, offset)]

    return r"""
#include "binary_motion.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned guint;
typedef int GtkButton;
typedef void *gpointer;
#define GTK_WIDGET(b) (b)
#define g_ptr_array_index(a,i) ((a)->items[(i)])
#define g_malloc0_n calloc
#define g_new(t,n) ((t*)malloc((n)*sizeof(t)))
static void gtk_widget_queue_draw(void *w) { (void)w; }
""" + block("typedef struct {\n    char *name", "} BinaryRow;") + r"""
} BinaryRow;
typedef struct { guint len; BinaryRow **items; } Array;
typedef struct {
    Array *rows;
    BinaryRow *selected;
    bool limit, *mask;
    guint *points, point_count;
    BsBinaryMotion motion;
    int *end_button[2];
    void *canvas;
    float link_xy[4];
    unsigned link_valid;
} BinaryView;
static unsigned clicks;
static void reveal(BinaryView *v, BinaryRow *target) {
    ++clicks;
    v->selected = target;
}
""" + block("static BinaryRow *last_row", "void bs_binary_flags") + block(
        "void bs_binary_endpoint", "void bs_binary_transparency") + block(
        "static BinaryRow *endpoint_target", "static void request_focus") + block(
        "static void endpoint_clicked", "static void primary_clicked") + block(
        "void bs_binary_link_point", "void bs_binary_marker_point") + r"""
int main(void) {
    BinaryRow a={.id=0,.index=0,.class_name="Attachment",.available=32};
    BinaryRow b={.id=-4,.index=2,.class_name="Bone",.available=32};
    BinaryRow owner={.id=73,.index=1,.class_name="Beam"};
    BinaryRow part={.id=8,.index=3,.class_name="Part",.available=32};
    BinaryRow *rows[]={&a,&owner,&b,&part};
    Array items={2,rows};
    int left=0, right=1;
    BinaryView v={.rows=&items,.selected=&owner,.end_button={&left,&right}};
    bs_binary_endpoint(&v,-1,0,0,true);
    bs_binary_endpoint(&v,2,0,0,true);
    assert(!owner.link && !endpoint_target(&v,NULL,0));
    for (int slot=0;slot<2;slot++) {
        for (int index=-2;index<=4;index++) {
            for (int id=-5;id<=74;id++) {
                items.len=2;
                bs_binary_endpoint(&v,slot,id,index,true);
                items.len=4;
                BinaryRow *target=index==0 && id==0 ? &a : index==2 && id==-4 ? &b : NULL;
                v.selected=&owner;
                assert(endpoint_target(&v,&owner,slot)==target);
                assert(bs_binary_link_row(&v,slot)==(target ? index : -1));
                endpoint_clicked(v.end_button[slot],&v);
                assert(v.selected==(target ? target : &owner));
            }
        }
    }
    assert(clicks==4);
    v.selected=&owner;
    items.len=2;
    bs_binary_endpoint(&v,0,-4,2,true);
    bs_binary_endpoint(&v,1,0,0,true);
    assert(!endpoint_target(&v,&owner,0));
    items.len=4;
    bs_binary_link_point(&v,0,NAN,1);
    bs_binary_link_point(&v,1,1,INFINITY);
    assert(!v.link_valid);
    bs_binary_link_point(&v,0,1,2);
    bs_binary_link_point(&v,1,3,4);
    assert(v.link_valid==3 && v.link_xy[3]==4);
    frame_endpoints(NULL,&v);
    assert(v.point_count==2 && v.points[0]==2 && v.points[1]==0);
    for (unsigned i=0;i<4;i++) assert(!v.mask[i]);
    v.mask[3]=true;
    owner.ends[0].row=0;
    owner.ends[0].id=0;
    frame_endpoints(NULL,&v);
    assert(!v.mask[3] && v.point_count==1 && v.points[0]==0 && v.motion.count==1);
    a.available=0;
    assert(endpoint_target(&v,&owner,0)==&a && bs_binary_link_row(&v,0)==-1);
    v.motion.count=0;
    frame_endpoints(NULL,&v);
    assert(!bs_motion_pending(&v.motion));
    a.available=32;
    owner.in_world=false;
    assert(bs_binary_link_row(&v,1)==-1);
    owner.in_world=true;
    v.limit=true;
    assert(bs_binary_link_row(&v,1)==-1 && endpoint_target(&v,&owner,1)==&a);
    free(owner.ends);
    free(v.mask);
    free(v.points);
    return 0;
}
"""


class BinaryEndpointTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"), "requires a C compiler")
    def test_click_and_frame(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "links"
            subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", "-O2",
                            "-I", NATIVE, "-x", "c", "-", "-o", exe], input=harness(),
                           text=True, timeout=30, check=True)
            subprocess.run([exe], timeout=5, check=True)


if __name__ == "__main__":
    unittest.main()
