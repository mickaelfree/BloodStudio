# SPDX-License-Identifier: GPL-3.0-only
"""Cross-check Explorer framing against independent preorder subtree walks."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


NATIVE = Path(__file__).resolve().parents[1] / "studio/native"
HARNESS = r"""
#include "binary_tree.h"
#include <assert.h>

enum { WIDTH = 7, DEEP = 100000 };

// Every ordered forest of seven rows, including multiple roots. Try every
// combination of selected rows, even those separated by gaps after a search.
static size_t check_forest(BsTreeNode *tree, size_t i) {
    if (i<WIDTH) {
        size_t count = 0;
        uint32_t max = i ? tree[i-1].depth+1 : 0;
        for (uint32_t depth=0; depth<=max; ++depth) {
            tree[i] = (BsTreeNode){depth, bs_binary_parent(tree,i,depth), i%2==0};
            count += check_forest(tree,i+1);
        }
        return count;
    }
    for (unsigned sel=0; sel<(1u<<WIDTH); ++sel) {
        bool expected[WIDTH] = {false}, actual[WIDTH];
        for (size_t j=0; j<WIDTH; ++j) {
            actual[j] = (sel & (1u<<j)) != 0;
            if (!actual[j]) continue;
            // Directly enumerate each selected subtree using depths alone.
            expected[j] = true;
            for (size_t k=j+1; k<WIDTH && tree[k].depth>tree[j].depth; ++k)
                expected[k] = true;
        }
        bs_binary_focus_mask(tree,WIDTH,actual);
        for (size_t j=0; j<WIDTH; ++j) assert(actual[j]==expected[j]);
    }
    return 1;
}

int main(void) {
    bs_binary_focus_mask(NULL,0,NULL);
    BsTreeNode forest[WIDTH];
    assert(check_forest(forest,0)==429);

    // One folded chain crossing many Explorer pages, then an unselected
    // sibling and a separate selected root. Avoid a large stack allocation.
    static BsTreeNode tree[DEEP+3];
    static bool mask[DEEP+3];
    for (size_t i=0; i<=DEEP; ++i)
        tree[i] = (BsTreeNode){(uint32_t)i, bs_binary_parent(tree,i,(uint32_t)i), true};
    tree[DEEP+1] = (BsTreeNode){1, bs_binary_parent(tree,DEEP+1,1), false};
    tree[DEEP+2] = (BsTreeNode){0, SIZE_MAX, false};
    mask[99] = mask[DEEP+2] = true;
    bs_binary_focus_mask(tree,DEEP+3,mask);
    for (size_t i=0; i<=DEEP; ++i) assert(mask[i]==(i>=99));
    assert(!mask[DEEP+1] && mask[DEEP+2]);
    return 0;
}
"""


@unittest.skipUnless(shutil.which("cc"), "requires a C17 compiler")
class BinaryTreeTests(unittest.TestCase):
    def test_selection_descendants(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "focus"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-O2", "-I", NATIVE, "-x", "c", "-", "-o", exe],
                           text=True, input=HARNESS, check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
