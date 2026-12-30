# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the same offset accumulator used by the GTK and Blood bridge."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


NATIVE = Path(__file__).resolve().parents[1] / "studio/native"
HARNESS = r"""
#include "binary_motion.h"
#include <assert.h>

static void expect(BsBinaryMotion *m, int32_t cmd, float dx, float dy, float px, float py) {
    float x,y,u,v;
    assert(bs_motion_poll_at(m,&x,&y,&u,&v)==cmd);
    assert(x==dx && y==dy && u==px && v==py);
}

static void batches(int32_t cmd) {
    BsBinaryMotion a = {0};
    for (int batch=1; batch<=128; ++batch) {
        if (cmd==BS_PAN) bs_pan_begin(&a);
        else bs_motion_begin(&a);
        float sum_x=0, sum_y=0;
        for (int i=1; i<=128; ++i) {
            double ax=(i%11)*0.25-i*0.5, ay=(i%5)*0.5+i*0.25;
            if (cmd==BS_PAN) bs_pan_offset(&a,ax,ay);
            else bs_motion_offset(&a,ax,ay);
            if (i%batch && i!=128) continue;
            while (bs_motion_pending(&a)) {
                float x,y;
                assert(bs_motion_poll(&a,&x,&y)==cmd);
                sum_x+=x;
                sum_y+=y;
            }
            assert(sum_x==ax && sum_y==ay);
            // drag-end may repeat the last update.
            if (cmd==BS_PAN) bs_pan_offset(&a,ax,ay);
            else bs_motion_offset(&a,ax,ay);
            assert(!bs_motion_pending(&a));
        }
    }
}

static void ordered_inputs(void) {
    BsBinaryMotion a = {0};
    bs_motion_begin(&a);
    bs_pan_begin(&a);
    bs_motion_offset(&a,2,500);
    bs_motion_offset(&a,1,490); // reverse after possible pitch clamp
    bs_pan_offset(&a,3,7);
    bs_pan_offset(&a,5,4);
    bs_motion_wheel_at(&a,1,false,10.25,8.5);
    bs_motion_wheel_at(&a,1,false,460,380);
    bs_motion_wheel_at(&a,-0.125,true,0,0);
    bs_motion_wheel_at(&a,0.25,false,NAN,17);
    bs_motion_wheel_at(&a,1.5,true,639.5,480);
    bs_pan_offset(&a,0,-1);
    bs_motion_offset(&a,0,400);
    expect(&a,BS_ORBIT,2,500,320,240);
    expect(&a,BS_ORBIT,-1,-10,320,240);
    expect(&a,BS_PAN,5,4,320,240);
    expect(&a,BS_WHEEL,0,1,10.25,8.5);
    expect(&a,BS_WHEEL,0,1,460,380);
    expect(&a,BS_FINE_WHEEL,0,-0.125,0,0);
    expect(&a,BS_WHEEL,0,0.25,320,240);
    expect(&a,BS_FINE_WHEEL,0,1.5,320,240);
    expect(&a,BS_PAN,-5,-5,320,240);
    expect(&a,BS_ORBIT,-1,-90,320,240);
    expect(&a,0,0,0,320,240);
    bs_pan_begin(&a);
    bs_pan_offset(&a,4,0);
    bs_pan_offset(&a,0,0);
    expect(&a,BS_PAN,4,0,320,240);
    expect(&a,BS_PAN,-4,0,320,240);
}

static void saturation(void) {
    BsBinaryMotion a = {0};
    for (int pass=0; pass<BS_MOTION_CAPACITY; ++pass) {
        // Exercise every possible wrap point and a saturated focus request.
        for (int i=0;i<BS_MOTION_CAPACITY+1;++i) bs_motion_wheel(&a,i+1,false);
        for (int i=0;i<BS_MOTION_CAPACITY;++i) expect(&a,BS_WHEEL,0,i+1,320,240);
        assert(!bs_motion_pending(&a));
        for (int i=0;i<BS_MOTION_CAPACITY;++i) bs_motion_wheel(&a,-i-1,true);
        bs_motion_request(&a,BS_FOCUS);
        for (int i=0;i<BS_MOTION_CAPACITY-1;++i) expect(&a,BS_FINE_WHEEL,0,-i-1,320,240);
        expect(&a,BS_FOCUS,0,0,320,240);
        bs_motion_request(&a,BS_FOCUS);
        bs_motion_wheel(&a,2,true);
        bs_motion_request(&a,BS_FOCUS);
        expect(&a,BS_FINE_WHEEL,0,2,320,240);
        expect(&a,BS_FOCUS,0,0,320,240);
        bs_pan_begin(&a);
        bs_pan_offset(&a,10,5);
        bs_motion_wheel(&a,1,false);
        bs_motion_request(&a,BS_CONTENT);
        expect(&a,BS_CONTENT,0,0,320,240);
        bs_pan_offset(&a,12,4);
        expect(&a,BS_PAN,2,-1,320,240);
        bs_motion_wheel(&a,1,false);
        expect(&a,BS_WHEEL,0,1,320,240);
        assert(!bs_motion_pending(&a));
    }
}

int main(void) {
    batches(BS_ORBIT);
    batches(BS_PAN);
    ordered_inputs();
    saturation();
    BsBinaryMotion a = {0}, b = {0};
    float x, y;
    assert(!bs_motion_pending(&a));
    bs_motion_begin(&a);
    bs_pan_begin(&a);
    bs_pan_offset(&a,1,INFINITY);
    bs_pan_offset(&a,2,1e15);
    bs_pan_offset(&a,NAN,8);
    bs_motion_wheel(&a,0,false);
    bs_motion_wheel(&a,INFINITY,true);
    bs_motion_wheel(&a,NAN,true);
    bs_motion_wheel(&a,1e300,false);
    bs_motion_offset(&a,NAN,22);
    bs_motion_offset(&a,44,INFINITY);
    bs_motion_offset(&a,1e15,3);
    bs_motion_request(&a,29);
    assert(!bs_motion_pending(&a));
    bs_motion_offset(&a,-90,-45);
    bs_motion_offset(&a,-360,-180);
    bs_motion_request(&a,BS_FOCUS);
    assert(bs_motion_pending(&a) && !bs_motion_pending(&b));
    assert(bs_motion_poll(&a,&x,&y)==BS_ORBIT && x==-360 && y==-180);
    assert(bs_motion_poll(&a,&x,&y)==BS_FOCUS && x==0 && y==0);
    bs_motion_offset(&a,50,45);
    bs_motion_request(&a,BS_FULL);
    bs_motion_request(&b,BS_CONTENT);
    assert(bs_motion_poll(&a,&x,&y)==BS_FULL && x==0 && y==0);
    assert(bs_motion_poll(&a,&x,&y)==0);
    assert(bs_motion_poll(&b,&x,&y)==BS_CONTENT && x==0 && y==0);
    bs_motion_begin(&a);
    bs_motion_offset(&a,1,2);
    assert(bs_motion_poll(&a,&x,&y)==BS_ORBIT && x==1 && y==2);
}
"""


@unittest.skipUnless(shutil.which("cc"), "requires a C17 compiler")
class BinaryMotionTests(unittest.TestCase):
    def test_drag_delivery_and_reset(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "motion"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-O2", "-I", NATIVE, "-x", "c", "-", "-o", exe],
                           text=True, input=HARNESS, check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
