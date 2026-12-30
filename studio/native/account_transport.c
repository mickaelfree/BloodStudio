// SPDX-License-Identifier: GPL-3.0-only
// Roblox public client with PKCE. Identity comes from the fixed HTTPS UserInfo
// endpoint. Ignore ID tokens and refresh tokens. Never read a browser cookie.
#include "account_transport.h"
#include <curl/curl.h>
#include <jansson.h>
#include <string.h>

#define OAUTH "https://apis.roblox.com/oauth/v1/"

void bs_profile_free(BsProfile *profile) {
    if (!profile) return;
    g_free(profile->id);
    g_free(profile->username);
    g_free(profile->display);
    g_free(profile);
}

static void wipe(void *bytes, size_t length) {
    volatile unsigned char *p = bytes;
    while (length--) *p++ = 0;
}

static gboolean digits(const char *s, size_t max) {
    return s && s[0] >= '1' && s[0] <= '9' && strlen(s) <= max &&
           strspn(s, "0123456789") == strlen(s);
}

static gboolean valid_inputs(const char *client_id, const char *code, const char *verifier) {
    if (!digits(client_id, 64) || !code || !*code || strlen(code) > 4096 ||
        !verifier || strlen(verifier) < 43 || strlen(verifier) > 128) return FALSE;
    for (; *code; ++code)
        if (*code < 33 || *code > 126) return FALSE;
    for (; *verifier; ++verifier)
        if (!g_ascii_isalnum(*verifier) && !strchr("-._~", *verifier)) return FALSE;
    return TRUE;
}

typedef struct {
    char body[65536];
    size_t size;
} Response;

static size_t receive(char *bytes, size_t size, size_t count, void *context) {
    Response *response = context;
    if (!size || count > (sizeof(response->body) - response->size) / size) return 0;
    memcpy(response->body + response->size, bytes, size * count);
    response->size += size * count;
    return size * count;
}

static int interrupted(void *context, curl_off_t a, curl_off_t b, curl_off_t c, curl_off_t d) {
    (void)a; (void)b; (void)c; (void)d;
    return g_cancellable_is_cancelled(context);
}

static gboolean cancelled(GCancellable *cancel, GError **error) {
    if (!g_cancellable_is_cancelled(cancel)) return FALSE;
    g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Sign-in cancelled.");
    return TRUE;
}

static gboolean json_type_header(const char *type) {
    if (!type || g_ascii_strncasecmp(type, "application/json", 16)) return FALSE;
    type += 16;
    type += strspn(type, " \t");
    return !*type || *type == ';';
}

// Never pass through provider errors, headers, URLs or libcurl diagnostics.
static json_t *request(const char *form, const char *token, GCancellable *cancel, GError **error) {
    if (cancelled(cancel, error)) return NULL;
    Response response = {0};
    json_t *json = NULL;
    struct curl_slist *headers = NULL;
    CURL *curl = curl_easy_init();
    long status = 0;
    char *type = NULL;
    if (!curl) goto done;
#define SET(k, v) do { if (curl_easy_setopt(curl, CURLOPT_##k, v) != CURLE_OK) goto done; } while (0)
    SET(URL, form ? OAUTH "token" : OAUTH "userinfo");
    SET(PROTOCOLS_STR, "https");
    SET(FOLLOWLOCATION, 0L);
    SET(PROXY, "");
    SET(SSL_VERIFYHOST, 2L);
    SET(SSL_VERIFYPEER, 1L);
    SET(NOSIGNAL, 1L);
    SET(CONNECTTIMEOUT, 5L);
    SET(TIMEOUT, 12L);
    SET(WRITEFUNCTION, receive);
    SET(WRITEDATA, &response);
    SET(NOPROGRESS, 0L);
    SET(XFERINFOFUNCTION, interrupted);
    SET(XFERINFODATA, cancel);
    if (form) {
        // libcurl's POSTFIELDS sends application/x-www-form-urlencoded.
        SET(POSTFIELDS, form);
    } else {
        g_autofree char *auth = g_strconcat("Authorization: Bearer ", token, NULL);
        headers = curl_slist_append(NULL, auth);
        wipe(auth, strlen(auth));
        if (!headers) goto done;
        SET(HTTPHEADER, headers);
    }
#undef SET
    if (curl_easy_perform(curl) != CURLE_OK ||
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status) != CURLE_OK || status != 200 ||
        curl_easy_getinfo(curl, CURLINFO_CONTENT_TYPE, &type) != CURLE_OK ||
        !json_type_header(type)) goto done;
    json = json_loadb(response.body, response.size, JSON_REJECT_DUPLICATES, NULL);
done:
    if (curl) curl_easy_cleanup(curl);
    if (headers) wipe(headers->data, strlen(headers->data));
    curl_slist_free_all(headers);
    wipe(response.body, response.size);
    if (cancelled(cancel, error)) {
        json_decref(json);
        return NULL;
    }
    if (!json_is_object(json) || json_object_get(json, "error")) {
        json_decref(json);
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED,
            form ? "Roblox sign-in failed. Check your connection and app settings, then try again."
                 : "Could not verify the Roblox profile. Please sign in again.");
        return NULL;
    }
    return json;
}

static gboolean valid_bearer(const char *token) {
    if (!token || !*token || *token == '=' || strlen(token) > 16384) return FALSE;
    for (; *token && *token != '='; ++token)
        if (!g_ascii_isalnum(*token) && !strchr("-._~+/", *token)) return FALSE;
    return token[strspn(token, "=")] == 0;
}

static gboolean valid_name(const char *s) {
    if (!s || !*s || strlen(s) > 256 || !g_utf8_validate(s, -1, NULL)) return FALSE;
    gboolean visible = FALSE;
    for (; *s; s = g_utf8_next_char(s)) {
        gunichar c = g_utf8_get_char(s);
        if (!g_unichar_isprint(c) || c == 0x2028 || c == 0x2029) return FALSE;
        if (!g_unichar_isspace(c)) visible = TRUE;
    }
    return visible;
}

BsProfile *bs_fetch_profile(const char *client_id, const char *code, const char *verifier,
                            GCancellable *cancel, GError **error) {
    if (cancelled(cancel, error)) return NULL;
    if (!valid_inputs(client_id, code, verifier)) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT, "Invalid sign-in request.");
        return NULL;
    }
    static gsize initialized;
    if (g_once_init_enter(&initialized))
        g_once_init_leave(&initialized, curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK ? 1 : 2);
    if (initialized != 1) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Could not start secure sign-in.");
        return NULL;
    }
    g_autofree char *redirect = g_uri_escape_string(BS_REDIRECT_URI, NULL, FALSE);
    g_autofree char *escaped = g_uri_escape_string(code, NULL, FALSE);
    g_autofree char *form = g_strdup_printf("grant_type=authorization_code&client_id=%s"
        "&code=%s&code_verifier=%s&redirect_uri=%s", client_id, escaped, verifier, redirect);
    wipe(escaped, strlen(escaped));
    gint64 start = g_get_monotonic_time();
    json_auto_t *tokens = request(form, NULL, cancel, error);
    wipe(form, strlen(form));
    if (!tokens) return NULL;
    const char *token = json_string_value(json_object_get(tokens, "access_token"));
    const char *kind = json_string_value(json_object_get(tokens, "token_type"));
    json_int_t seconds = json_integer_value(json_object_get(tokens, "expires_in"));
    json_t *scopes = json_object_get(tokens, "scope");
    const char *scope = json_string_value(scopes);
    if (!valid_bearer(token) || !kind || g_ascii_strcasecmp(kind, "Bearer") || seconds <= 0 ||
        (scopes && g_strcmp0(scope, "openid profile") && g_strcmp0(scope, "profile openid"))) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA,
                            "Roblox did not grant profile access. Check the app permissions.");
        return NULL;
    }
    gint64 expiry = start + MIN(seconds, 900) * G_TIME_SPAN_SECOND;
    json_auto_t *info = request(NULL, token, cancel, error);
    if (!info) return NULL;
    const char *id = json_string_value(json_object_get(info, "sub"));
    const char *user = json_string_value(json_object_get(info, "preferred_username"));
    json_t *display_name = json_object_get(info, "name");
    const char *name = json_string_value(display_name ? display_name : json_object_get(info, "nickname"));
    if (!digits(id, 19) || (strlen(id) == 19 && strcmp(id, "9223372036854775807") > 0) ||
        !valid_name(user) || !valid_name(name) || g_get_monotonic_time() >= expiry) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA,
                            "Roblox did not return a valid profile. Please sign in again.");
        return NULL;
    }
    BsProfile *profile = g_new(BsProfile, 1);
    *profile = (BsProfile){g_strdup(id), g_strdup(user), g_strdup(name), expiry};
    return profile;
}
