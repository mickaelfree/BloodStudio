// SPDX-License-Identifier: GPL-3.0-only
#include "account_callback.h"
#include <libsoup/soup.h>
#include <string.h>

#define HOST "localhost:" G_STRINGIFY(BS_CALLBACK_PORT)

struct BsCallback {
    SoupServer *server;
    BsCodeHandler ready;
    gpointer data;
    char *state, *code;
    const char *error;
    guint pending;
};

static gboolean valid_value(const char *text, size_t limit) {
    if (!text || !*text || strlen(text) > limit) return FALSE;
    for (; *text; ++text)
        if (*text < 33 || *text > 126) return FALSE;
    return TRUE;
}

// Soup's decoded parameter table drops duplicate keys. Parse the original
// query once and reject ambiguous or malformed replies before consuming state.
static gboolean accept_query(BsCallback *cb, const char *query) {
    if (!query || !*query || strlen(query) > 8192 || g_str_has_suffix(query, "&")) return FALSE;
    GUriParamsIter it;
    g_uri_params_iter_init(&it, query, -1, "&", G_URI_PARAMS_WWW_FORM);
    g_autoptr(GError) parse_error = NULL;
    g_autoptr(GHashTable) pairs = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    char *key, *value;
    while (g_uri_params_iter_next(&it, &key, &value, &parse_error)) {
        if (!g_hash_table_insert(pairs, key, value)) return FALSE;
        if (strcmp(key, "code") && strcmp(key, "state") && strcmp(key, "error") &&
            strcmp(key, "error_description") && strcmp(key, "error_uri")) return FALSE;
    }
    if (parse_error || g_strcmp0(g_hash_table_lookup(pairs, "state"), cb->state)) return FALSE;
    const char *code = g_hash_table_lookup(pairs, "code");
    const char *error = g_hash_table_lookup(pairs, "error");
    if (code && !error && g_hash_table_size(pairs) == 2 && valid_value(code, 4096)) {
        cb->code = g_strdup(code);
        return TRUE;
    }
    if (!code && valid_value(error, 128) && strspn(error, "abcdefghijklmnopqrstuvwxyz_") == strlen(error)) {
        cb->error = !strcmp(error, "access_denied") ? "Roblox authorization was declined."
                                                    : "Roblox authorization failed.";
        return TRUE;
    }
    return FALSE;
}

static gboolean deliver(gpointer data) {
    BsCallback *cb = data;
    cb->pending = 0;
    g_autofree char *code = g_steal_pointer(&cb->code);
    cb->ready(code, cb->error, cb->data); // May free cb.
    return G_SOURCE_REMOVE;
}

static void response_finished(SoupServerMessage *msg, SoupServer *server) {
    (void)msg;
    BsCallback *cb = g_object_get_data(G_OBJECT(server), "bs-callback");
    if (cb) cb->pending = g_idle_add_full(G_PRIORITY_DEFAULT, deliver, cb, NULL);
}

static void handle(SoupServer *server, SoupServerMessage *msg, const char *path,
                   GHashTable *query, gpointer data) {
    (void)query;
    (void)data;
    static const char done[] = "<!doctype html><html lang=en><meta charset=utf-8>"
        "<title>BloodStudio</title><p>You can close this tab and return to BloodStudio.</p></html>";
    static const char invalid[] = "<!doctype html><html lang=en><meta charset=utf-8>"
        "<title>BloodStudio</title><p>Invalid sign-in request.</p></html>";
    BsCallback *cb = g_object_get_data(G_OBJECT(server), "bs-callback");
    SoupMessageHeaders *headers = soup_server_message_get_request_headers(msg);
    const char *host = soup_message_headers_get_list(headers, "Host");
    GUri *uri = soup_server_message_get_uri(msg);
    soup_message_body_set_accumulate(soup_server_message_get_request_body(msg), FALSE);
    gboolean accepted = cb && cb->state && !strcmp(soup_server_message_get_method(msg), "GET") &&
        host && !g_ascii_strcasecmp(host, HOST) && !strcmp(path, BS_CALLBACK_PATH) &&
        !g_strcmp0(g_uri_get_scheme(uri), "http") && !g_strcmp0(g_uri_get_host(uri), "localhost") &&
        g_uri_get_port(uri) == BS_CALLBACK_PORT && !g_uri_get_userinfo(uri) && !g_uri_get_fragment(uri) &&
        !soup_message_headers_get_one(headers, "Transfer-Encoding") &&
        !soup_message_headers_get_one(headers, "Content-Length") &&
        accept_query(cb, g_uri_get_query(uri));
    if (accepted) {
        g_clear_pointer(&cb->state, g_free);
        // Let the browser receive its response before ready can close the server.
        g_signal_connect_object(msg, "finished", G_CALLBACK(response_finished), server, 0);
    }
    SoupMessageHeaders *reply = soup_server_message_get_response_headers(msg);
    soup_message_headers_replace(reply, "Connection", "close");
    soup_message_headers_replace(reply, "Cache-Control", "no-store");
    soup_message_headers_replace(reply, "Referrer-Policy", "no-referrer");
    soup_message_headers_replace(reply, "Content-Security-Policy",
                                 "default-src 'none'; frame-ancestors 'none'; base-uri 'none'");
    soup_server_message_set_status(msg, accepted ? SOUP_STATUS_OK : SOUP_STATUS_BAD_REQUEST, NULL);
    const char *page = accepted ? done : invalid;
    soup_server_message_set_response(msg, "text/html; charset=utf-8", SOUP_MEMORY_STATIC,
                                     page, strlen(page));
}

BsCallback *bs_callback_new(const char *state, BsCodeHandler ready, gpointer data, GError **error) {
    if (!valid_value(state, 512) || !ready) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT, "Invalid sign-in request.");
        return NULL;
    }
    g_autoptr(SoupServer) server = soup_server_new("raw-paths", TRUE, NULL);
    if (!soup_server_listen_local(server, BS_CALLBACK_PORT, 0, error)) return NULL;
    BsCallback *cb = g_new0(BsCallback, 1);
    cb->server = g_steal_pointer(&server);
    cb->ready = ready;
    cb->data = data;
    cb->state = g_strdup(state);
    g_object_set_data(G_OBJECT(cb->server), "bs-callback", cb);
    soup_server_add_early_handler(cb->server, NULL, handle, NULL, NULL);
    return cb;
}

void bs_callback_free(BsCallback *cb) {
    if (!cb) return;
    g_clear_handle_id(&cb->pending, g_source_remove);
    g_object_set_data(G_OBJECT(cb->server), "bs-callback", NULL);
    soup_server_disconnect(cb->server);
    g_object_unref(cb->server);
    g_free(cb->code);
    g_free(cb->state);
    g_free(cb);
}
