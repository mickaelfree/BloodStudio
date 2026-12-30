// SPDX-License-Identifier: GPL-3.0-only
// Roblox Open Cloud public client, RFC 7636 S256.
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include "account_request.h"
#include "account_transport.h"
#include <errno.h>
#include <gio/gio.h>
#include <string.h>
#include <sys/random.h>

gboolean bs_client_id_valid(const char *client_id) {
    if (!client_id || !client_id[0] || client_id[0] == '0') return FALSE;
    for (size_t i = 0; client_id[i]; ++i) {
        if (i >= 64 || !g_ascii_isdigit(client_id[i])) return FALSE;
    }
    return TRUE;
}

static char *base64url(const guint8 *bytes, gsize length) {
    char *value = g_base64_encode(bytes, length);
    for (char *p = value; *p; ++p) {
        if (*p == '+') *p = '-';
        else if (*p == '/') *p = '_';
        else if (*p == '=') { *p = '\0'; break; }
    }
    return value;
}

BsRequest *bs_request_new(const char *client_id, GError **error) {
    if (!bs_client_id_valid(client_id)) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT,
                            "Enter the numeric OAuth client ID for BloodStudio.");
        return NULL;
    }
    // Two independent 256-bit values. Never derive the verifier from public state.
    guint8 random_bytes[64];
    for (size_t used = 0; used < sizeof random_bytes;) {
        ssize_t got = getrandom(random_bytes + used, sizeof random_bytes - used, 0);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) {
            explicit_bzero(random_bytes, sizeof random_bytes);
            g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED,
                                "Secure randomness is unavailable. Try signing in again.");
            return NULL;
        }
        used += (size_t)got;
    }
    BsRequest *r = g_new0(BsRequest, 1);
    r->verifier = base64url(random_bytes, 32);
    r->state = base64url(random_bytes + 32, 32);
    explicit_bzero(random_bytes, sizeof random_bytes);
    g_autoptr(GChecksum) sha = g_checksum_new(G_CHECKSUM_SHA256);
    guint8 digest[32];
    gsize length = sizeof digest;
    g_checksum_update(sha, (const guchar *)r->verifier, strlen(r->verifier));
    g_checksum_get_digest(sha, digest, &length);
    g_autofree char *challenge = base64url(digest, length);
    g_autofree char *redirect = g_uri_escape_string(BS_REDIRECT_URI, NULL, FALSE);
    // The remaining substitutions are digits or unpadded base64url characters.
    r->url = g_strdup_printf("https://apis.roblox.com/oauth/v1/authorize"
                             "?client_id=%s&redirect_uri=%s&response_type=code"
                             "&scope=openid%%20profile&prompt=select_account"
                             "&state=%s&code_challenge=%s&code_challenge_method=S256",
                             client_id, redirect, r->state, challenge);
    return r;
}

void bs_request_free(BsRequest *r) {
    if (!r) return;
    if (r->verifier) explicit_bzero(r->verifier, strlen(r->verifier));
    g_free(r->verifier);
    g_free(r->state);
    g_free(r->url);
    g_free(r);
}
