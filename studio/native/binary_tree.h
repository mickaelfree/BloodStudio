// SPDX-License-Identifier: GPL-3.0-only
// Single selection adapted from Rustudio src/explorer.rs at a00f0eb8.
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
