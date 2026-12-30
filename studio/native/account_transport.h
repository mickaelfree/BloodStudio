// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <gio/gio.h>

#define BS_REDIRECT_URI "http://localhost:53682/oauth/callback"

typedef struct {
    char *id, *username, *display;
    gint64 expires_at;  // microseconds on the g_get_monotonic_time() clock
} BsProfile;

// Worker-thread only. Inputs are borrowed. No token leaves the exchange.
BsProfile *bs_fetch_profile(const char *client_id, const char *code, const char *verifier,
                            GCancellable *cancel, GError **error);
void bs_profile_free(BsProfile *profile);
