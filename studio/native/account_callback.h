// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <gio/gio.h>

#define BS_CALLBACK_PORT 53682
#define BS_CALLBACK_PATH "/oauth/callback"

typedef struct BsCallback BsCallback;
// Exactly one of code and error is set. Both strings are borrowed during ready.
typedef void (*BsCodeHandler)(const char *code, const char *error, gpointer data);

// Use on the GTK main thread. Free once, either to cancel or from ready.
BsCallback *bs_callback_new(const char *state, BsCodeHandler ready, gpointer data, GError **error);
void bs_callback_free(BsCallback *cb);
