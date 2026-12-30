// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <glib.h>

// One browser attempt. Keep the verifier local to the token exchange.
typedef struct {
    char *state, *verifier, *url;
} BsRequest;

gboolean bs_client_id_valid(const char *client_id);
BsRequest *bs_request_new(const char *client_id, GError **error);
void bs_request_free(BsRequest *request);
