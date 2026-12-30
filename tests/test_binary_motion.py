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

int main(void) {
    BsBinaryMotion a = {0}, b = {0};
    float x, y;
    assert(!bs_motion_pending(&a));
    // Deliver the same 128 absolute GTK offsets at every batching interval.
    for (int batch=1; batch<=128; ++batch) {
        bs_motion_begin(&a);
        float sum_x=0, sum_y=0;
        for (int i=1; i<=128; ++i) {
            double ax=(i%11)*0.25-i*0.5, ay=(i%5)*0.5+i*0.25;
            bs_motion_offset(&a,ax,ay);
            if (i%batch && i!=128) continue;
            assert(bs_motion_poll(&a,&x,&y)==BS_ORBIT);
            sum_x+=x;
            sum_y+=y;
            assert(sum_x==ax && sum_y==ay);
            assert(!bs_motion_pending(&a));
            // drag-end may repeat the last update.
            bs_motion_offset(&a,ax,ay);
            assert(!bs_motion_pending(&a));
        }
    }
    bs_motion_begin(&a);
    bs_motion_offset(&a,NAN,22);
    bs_motion_offset(&a,44,INFINITY);
    bs_motion_offset(&a,1e15,3);
    bs_motion_request(&a,29);
    assert(!bs_motion_pending(&a));
    bs_motion_offset(&a,-90,-45);
    bs_motion_offset(&a,-360,-180);
    bs_motion_request(&a,BS_FOCUS);
    assert(bs_motion_pending(&a) && !bs_motion_pending(&b));
    assert(bs_motion_poll(&a,&x,&y)==BS_FOCUS && x==0 && y==0);
    assert(bs_motion_poll(&a,&x,&y)==BS_ORBIT && x==-360 && y==-180);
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
