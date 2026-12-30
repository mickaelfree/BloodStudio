// SPDX-License-Identifier: GPL-3.0-only
// Visible-order Shift selection in the native binary Explorer.
#include "binary_tree.h"
#include <assert.h>

static void check_intervals(void) {
    // All intervals through a page boundary. Mark the walked rows directly
    // instead of deriving the oracle with the production interval test.
    enum { N = 103 };
    for (size_t a = 0; a < N; ++a) {
        for (size_t b = 0; b < N; ++b) {
            bool expected[N] = {false};
            size_t count = 0;
            for (size_t i = a;;) {
                expected[i] = true;
                ++count;
                if (i == b) break;
                if (i < b) ++i; else --i;
            }
            BsBinaryRange r = bs_binary_range(N,a,b,true);
            assert(r.anchor == a && r.focus == b);
            assert(bs_binary_count(r) == count);
            for (size_t i = 0; i < N; ++i)
                assert(bs_binary_contains(r,i) == expected[i]);
            assert(!bs_binary_contains(r,N) && !bs_binary_contains(r,SIZE_MAX));
            r = bs_binary_range(N,a,b,false);
            assert(r.anchor == b && r.focus == b && bs_binary_count(r) == 1);
        }
    }
}

static void check_key_sequence(void) {
    // Move backward across the 100-row boundary, shrink and reverse.
    const size_t targets[] = {99,98,99,100,101};
    const size_t counts[] = {2,3,2,1,2};
    BsBinaryRange r = bs_binary_range(302,SIZE_MAX,100,false);
    for (size_t i = 0; i < sizeof targets / sizeof *targets; ++i) {
        size_t next = bs_binary_step(302,r.focus,i >= 2);
        r = bs_binary_range(302,r.anchor,next,true);
        assert(r.anchor == 100 && r.focus == targets[i]);
        assert(bs_binary_count(r) == counts[i]);
    }
    // Shift-click on a distant page while preserving the original anchor.
    r = bs_binary_range(302,r.anchor,301,true);
    assert(r.focus == 301 && r.anchor == 100);
    assert(bs_binary_count(r) == 202 && bs_binary_contains(r,200));
    assert(!bs_binary_contains(r,99));
    assert(bs_binary_step(302,r.focus,true) == r.focus);
}

static size_t position(const size_t *visible, size_t count, size_t id) {
    for (size_t i = 0; i < count; ++i)
        if (visible[i] == id) return i;
    return SIZE_MAX;
}

static void check_visible_rows(void) {
    // Two roots. Closing the first removes its nested children, while a
    // visible anchor under the second root moves to a different position.
    const uint32_t depths[] = {0,1,2,2,0,1,1};
    BsTreeNode tree[7] = {0};
    for (size_t i = 0; i < 7; ++i)
        tree[i] = (BsTreeNode){depths[i],bs_binary_parent(tree,i,depths[i]),false};
    tree[0].closed = true;
    size_t rows[7], n = 0;
    for (size_t i = 0; i < 7; i = bs_binary_next(tree,7,i))
        rows[n++] = i;
    assert(n == 4 && rows[0] == 0 && rows[1] == 4 && rows[2] == 5 && rows[3] == 6);
    BsBinaryRange r = bs_binary_range(n,position(rows,n,5),0,true);
    assert(bs_binary_count(r) == 3 && r.anchor == 2 && r.focus == 0);
    for (size_t id = 0; id < 7; ++id)
        assert(bs_binary_contains(r,position(rows,n,id)) == (id == 0 || id == 4 || id == 5));
    // The old position 2 now points at 5. A hidden anchor must fall back
    // to the requested row instead of silently adopting this replacement.
    r = bs_binary_range(n,position(rows,n,2),3,true);
    assert(bs_binary_count(r) == 1 && r.anchor == 3 && r.focus == 3);
    const size_t matches[] = {2,5,6};
    r = bs_binary_range(3,position(matches,3,6),0,true);
    assert(bs_binary_count(r) == 3);
    assert(!bs_binary_contains(r,position(matches,3,4)));
    r = bs_binary_range(3,position(matches,3,4),1,true);
    assert(r.anchor == 1 && r.focus == 1 && bs_binary_count(r) == 1);
}

static void check_limits(void) {
    BsBinaryRange none = bs_binary_range(0,0,0,true);
    assert(bs_binary_count(none) == 0 && !bs_binary_contains(none,0));
    assert(bs_binary_count(bs_binary_range(5,2,5,true)) == 0);
    assert(bs_binary_count(bs_binary_range(5,2,SIZE_MAX,false)) == 0);
    assert(bs_binary_count(bs_binary_range(5,5,2,true)) == 1);
    BsBinaryRange largest = bs_binary_range(SIZE_MAX,SIZE_MAX-1,0,true);
    assert(bs_binary_count(largest) == SIZE_MAX);
    assert(bs_binary_contains(largest,0) && !bs_binary_contains(largest,SIZE_MAX));
}

int main(void) {
    check_intervals();
    check_key_sequence();
    check_visible_rows();
    check_limits();
    return 0;
}
