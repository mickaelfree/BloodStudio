// SPDX-License-Identifier: GPL-3.0-only
// Arrow and Shift selection adapted from the Rustudio contributors'
// src/explorer.rs at a00f0eb849499ad604bdab700d1cd259e004e2df,
// lines 1099–1126 and 2043–2064.
// The decoder already validated preorder, depths and parent referents.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t depth;
    size_t parent;
    bool closed;
} BsTreeNode;

// During a sequential traversal each ancestor link is climbed at most once.
static inline size_t bs_binary_parent(const BsTreeNode *tree, size_t i, uint32_t depth) {
    if (!depth || !i) return SIZE_MAX;
    size_t p = i-1;
    while (p!=SIZE_MAX && tree[p].depth>=depth) p = tree[p].parent;
    return p;
}

// Rustudio src/app.rs walk_selected_parts at the revision above. The caller
// copies selected flags in document order, then intersects this mask with
// renderable boxes. Parents precede children even when folded or filtered out.
static inline void bs_binary_focus_mask(const BsTreeNode *tree, size_t count, bool *mask) {
    for (size_t i=0; i<count; ++i) {
        size_t parent = tree[i].parent;
        if (parent<i && mask[parent]) mask[i] = true;
    }
}

static inline bool bs_binary_reveal(BsTreeNode *tree, size_t i) {
    bool changed = false;
    for (size_t p=tree[i].parent; p!=SIZE_MAX; p=tree[p].parent) {
        changed |= tree[p].closed;
        tree[p].closed = false;
    }
    return changed;
}

static inline size_t bs_binary_next(const BsTreeNode *tree, size_t n, size_t i) {
    size_t j = i+1;
    if (tree[i].closed) while (j<n && tree[j].depth>tree[i].depth) ++j;
    return j;
}

static inline size_t bs_binary_step(size_t n, size_t current, bool down) {
    if (!n) return SIZE_MAX;
    if (current>=n) return 0;
    if (down) return current+1<n ? current+1 : current;
    return current ? current-1 : 0;
}

// Positions in the entire visible list (not the current page or referent
// numbers). Resolve the anchor by row identity after a filter or fold.
// Keep the moving end as focus even when it precedes the anchor.
typedef struct {
    size_t anchor, focus;
} BsBinaryRange;

static inline BsBinaryRange bs_binary_range(size_t n, size_t anchor,
                                            size_t target, bool extend) {
    if (target >= n) return (BsBinaryRange){SIZE_MAX, SIZE_MAX};
    if (!extend || anchor >= n) anchor = target;
    return (BsBinaryRange){anchor, target};
}

static inline bool bs_binary_contains(BsBinaryRange range, size_t position) {
    if (range.anchor == SIZE_MAX || range.focus == SIZE_MAX) return false;
    return (range.anchor <= position && position <= range.focus) ||
           (range.focus <= position && position <= range.anchor);
}

static inline size_t bs_binary_count(BsBinaryRange range) {
    if (range.anchor == SIZE_MAX || range.focus == SIZE_MAX) return 0;
    return 1 + (range.anchor < range.focus ? range.focus - range.anchor
                                          : range.anchor - range.focus);
}
