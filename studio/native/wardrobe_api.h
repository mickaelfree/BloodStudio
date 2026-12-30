// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <gio/gio.h>

typedef struct {
    gint64 id;
    int type;  // Roblox AvatarAssetType, 8 or 41 through 47
    char name[256];
} BsWardrobeItem;

typedef struct {
    guint count;
    BsWardrobeItem items[32];
    // RGB 0xRRGGBB: head, torso, left arm, right arm, left leg, right leg.
    guint32 rgb[6];
    gboolean has_colors;
} BsWardrobeResult;

// Copies the argument immediately. Use only on explicit user action. No
// credentials or account state are consulted by the worker. Use a fresh
// cancellable per request and discard outdated callbacks in the UI.
void bs_wardrobe_avatar(const char *id, GCancellable *cancel, GAsyncReadyCallback callback, gpointer data);
void bs_wardrobe_search(const char *keyword, GCancellable *cancel, GAsyncReadyCallback callback, gpointer data);
// Caller owns the returned record and releases it with g_free.
BsWardrobeResult *bs_wardrobe_finish(GAsyncResult *result, GError **error);
