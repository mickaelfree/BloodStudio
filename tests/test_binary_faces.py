# SPDX-License-Identifier: GPL-3.0-only
"""Run the binary viewport's actual fit and picking code without a GTK display."""
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile
import unittest

NATIVE = Path(__file__).resolve().parents[1] / "studio/native"
HARNESS = r"""
#include "binary_faces.h"
#include "binary_tree.h"
#include <assert.h>

static uint64_t pick_unlocked(const BsBinaryFace *faces, size_t n, BsBinaryFit fit, double x, double y) {
    return bs_binary_pick(faces,n,fit,x,y,NULL,0);
}

static void check_fit(void) {
    BsBinaryFace full = {0, {-100,-100, 800,-100, 800,500, -100,500}, 1};
    BsBinaryFit f = bs_binary_fit(960, 480);
    assert(f.x == 160 && f.y == 0 && f.scale == 1);
    assert(pick_unlocked(&full, 1, f, 160, 0) == 0);
    assert(pick_unlocked(&full, 1, f, 159, 0) == UINT64_MAX);
    assert(pick_unlocked(&full, 1, f, 800, 200) == UINT64_MAX);
    f = bs_binary_fit(320, 400);
    assert(f.x == 0 && f.y == 80 && f.scale == .5);
    assert(pick_unlocked(&full, 1, f, 300, 79) == UINT64_MAX);
    assert(pick_unlocked(&full, 1, f, 300, 319) == 0);
    assert(pick_unlocked(&full, 1, f, 300, 320) == UINT64_MAX);
    f = bs_binary_fit(991, 431);
    assert(pick_unlocked(&full, 1, f, f.x + f.scale * 640, 100) == UINT64_MAX);
    assert(pick_unlocked(&full, 1, f, f.x, f.y + f.scale * 480) == UINT64_MAX);
    assert(bs_binary_fit(0, 100).scale == 0);
    assert(bs_binary_fit(100, -1).scale == 0);
    assert(bs_binary_fit(NAN, 100).scale == 0);
    assert(bs_binary_fit(100, INFINITY).scale == 0);
    assert(pick_unlocked(&full, 1, (BsBinaryFit){0}, 0, 0) == UINT64_MAX);
    assert(pick_unlocked(&full, 1, f, NAN, 90) == UINT64_MAX);
    assert(pick_unlocked(NULL, 0, f, 10, 90) == UINT64_MAX);
}

static void check_overlap(void) {
    // A clipped final triangle
    // overlaps a clockwise diamond and a counterclockwise background.
    BsBinaryFace faces[] = {
        {0, {0,0, 0,240, 240,240, 240,0}, 1},
        {525, {100,20, 180,100, 100,180, 20,100}, .6f},
        {1, {100,100, 160,100, 100,160, 100,160}, .8f}
    };
    BsBinaryFit f = bs_binary_fit(640, 480);
    assert(pick_unlocked(faces, 3, f, 20, 20) == 0);
    assert(pick_unlocked(faces, 3, f, 20, 100) == 525);
    assert(pick_unlocked(faces, 3, f, 100, 100) == 1);
    assert(pick_unlocked(faces, 3, f, 130, 130) == 1);
    assert(pick_unlocked(faces, 3, f, 131, 130) == 525);
    assert(pick_unlocked(faces, 3, f, 600, 300) == UINT64_MAX);
    assert(pick_unlocked(faces, 2, f, 130, 130) == 525);
    // Row indices can be sparse. Locked faces are still painted, but
    // even a selected one must not block an unlocked part underneath.
    BsBinaryStyle styles[526] = {0};
    styles[1].transparency = 1;
    assert(bs_binary_pick(faces,3,f,110,110,styles,526)==1);
    styles[1].locked = styles[1].selected = 1;
    assert(bs_binary_pick(faces,3,f,110,110,styles,526)==525);
    styles[525].locked = 1;
    assert(bs_binary_pick(faces,3,f,110,110,styles,526)==0);
    styles[0].locked = 1;
    assert(bs_binary_pick(faces,3,f,110,110,styles,526)==UINT64_MAX);
    // Hit the same diagonal before and after a nonintegral resize.
    for (int w = 195; w <= 1500; ++w) {
        f = bs_binary_fit(w, 371);
        double x = f.x + f.scale * 130, y = f.y + f.scale * 130;
        assert(pick_unlocked(faces, 3, f, x, y) == 1);
        assert(pick_unlocked(faces, 3, f, x + f.scale, y) == 525);
    }
}

static void check_degenerate(void) {
    BsBinaryFace invalid[] = {
        {2, {2,2, 2,2, 2,2, 2,2}, 1},
        {3, {0,0, 10,10, 30,30, 30,30}, 1},
        {4, {0,0, 100,0, 100,NAN, 0,100}, 1},
        {5, {0,0, INFINITY,0, 100,100, 0,100}, 1}
    };
    BsBinaryFit f = bs_binary_fit(640, 480);
    assert(pick_unlocked(invalid, 4, f, 2, 2) == UINT64_MAX);
    assert(pick_unlocked(invalid, 4, f, 2, 4) == UINT64_MAX);
}

static void check_tree(void) {
    // PRNT order of the two synthetic services and the nested Harbor folder.
    const uint32_t depths[] = {0,1,2,2,0,1};
    const size_t parents[] = {SIZE_MAX,0,1,1,SIZE_MAX,4};
    BsTreeNode tree[6] = {0};
    for (size_t i=0;i<6;i++) {
        tree[i].depth = depths[i];
        tree[i].parent = bs_binary_parent(tree,i,depths[i]);
        assert(tree[i].parent==parents[i]);
    }
    tree[0].closed = tree[1].closed = tree[4].closed = true;
    assert(bs_binary_next(tree,6,0)==4);
    assert(bs_binary_next(tree,6,4)==6);
    assert(bs_binary_reveal(tree,3));
    assert(!tree[0].closed && !tree[1].closed && tree[4].closed);
    assert(!bs_binary_reveal(tree,2));
    assert(bs_binary_next(tree,6,1)==2);
    assert(bs_binary_step(0,0,true)==SIZE_MAX);
    assert(bs_binary_step(101,SIZE_MAX,true)==0);
    assert(bs_binary_step(101,0,false)==0);
    assert(bs_binary_step(101,99,true)==100);
    assert(bs_binary_step(101,100,true)==100);
    assert(bs_binary_step(101,100,false)==99);
    static BsTreeNode deep[65536];
    for (size_t i=0; i<65536; i++)
        deep[i]=(BsTreeNode){(uint32_t)i,bs_binary_parent(deep,i,(uint32_t)i),true};
    assert(bs_binary_next(deep,65536,0)==65536);
    assert(bs_binary_reveal(deep,65535));
    assert(!deep[0].closed && !deep[65534].closed && deep[65535].closed);
    assert(bs_binary_parent(deep,65536,1)==0);
}

int main(void) {
    check_tree();
    check_fit();
    check_overlap();
    check_degenerate();
    return 0;
}
"""


@unittest.skipUnless(shutil.which("cc"), "requires a C17 compiler")
class BinaryFacesTests(unittest.TestCase):
    def test_cairo_pixels(self):
        if not shutil.which("pkg-config") or subprocess.run(["pkg-config","--exists","cairo"]).returncode:
            self.skipTest("Cairo development files unavailable")
        flags = subprocess.check_output(["pkg-config","--cflags","--libs","cairo"],text=True)
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "paint"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-O2",
                            "-I", NATIVE, Path(__file__).with_name("binary_paint_test.c"),
                            *shlex.split(flags), "-o", exe], check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)

    def test_native_picking(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "pick"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-O2", "-I", NATIVE, "-x", "c", "-", "-o", exe],
                           text=True, input=HARNESS, check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
