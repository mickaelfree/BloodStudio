# SPDX-License-Identifier: GPL-3.0-only
"""Run the actual PrimaryPart lookup and click handler with a simulated Explorer."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

NATIVE = Path(__file__).resolve().parents[1] / "studio/native"


def harness():
    src = (NATIVE / "binary.c").read_text(encoding="utf-8")

    def block(start, end):
        return src[src.index(start):src.index(end, src.index(start))]

    return r"""
#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
typedef unsigned guint;
typedef int GtkButton;
typedef void *gpointer;
""" + block("typedef struct {\n    char *name", "} BinaryRow;") + r"""
} BinaryRow;
typedef struct { guint len; BinaryRow **items; } Array;
typedef struct { Array *rows; BinaryRow *selected; } BinaryView;
#define g_ptr_array_index(a,i) ((a)->items[(i)])
static unsigned clicks;
static void reveal(BinaryView *v, BinaryRow *target) {
    ++clicks;
    v->selected = target;
}
""" + block("static BinaryRow *last_row", "void bs_binary_flags") + block(
        "static BinaryRow *primary_target", "static void select_range") + block(
        "static void primary_clicked", "static void parent_clicked") + r"""
int main(void) {
    BinaryRow model={.id=73}, first={.id=0}, last={.id=-4};
    BinaryRow *rows[]={&first,&model,&last};
    Array items={2,rows};
    BinaryView v={&items,&model};
    assert(!primary_target(&v,NULL));
    assert(!primary_target(&v,&first));
    for (int i=-2; i<=3; ++i) {
        for (int id=-5; id<=74; ++id) {
            items.len=2; /* emitted immediately after model */
            bs_binary_model(&v,id,i);
            items.len=3; /* later rows now available */
            v.selected=&model;
            unsigned before=clicks;
            primary_clicked(NULL,&v);
            if (i==0 && id==0) assert(v.selected==&first && clicks==before+1);
            else if (i==2 && id==-4) assert(v.selected==&last && clicks==before+1);
            else assert(v.selected==&model && clicks==before);
        }
    }
    assert(clicks==2);
    return 0;
}
"""


class BinaryPrimaryTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"), "requires a C compiler")
    def test_primary_link(self):
        with tempfile.TemporaryDirectory() as tmp:
            executable = Path(tmp) / "primary"
            subprocess.run(["cc", "-x", "c", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-O2", "-", "-o", executable], text=True, input=harness(), check=True,
                           timeout=30)
            subprocess.run([executable], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
