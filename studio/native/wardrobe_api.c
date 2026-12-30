// SPDX-License-Identifier: GPL-3.0-only
// Read-only public metadata. The preview never follows asset URLs or
// shares an HTTP handle, cookie jar, OAuth token or proxy with the editor.
#include "wardrobe_api.h"
#include <curl/curl.h>
#include <jansson.h>
#include <string.h>

#define AVATAR "https://avatar.roblox.com/v4/avatar/users/"
#define SEARCH "https://catalog.roblox.com/v1/search/items/details?Category=11&Keyword="
#define MAX_BODY (128u * 1024u)
#define MAX_ID G_GINT64_CONSTANT(9007199254740991) // Exact positive integer in Luau.

typedef struct {
    char body[MAX_BODY];
    size_t size;
} Reply;

typedef struct {
    gboolean avatar;
    char *url;
} Request;

static void request_free(gpointer data) {
    Request *request = data;
    g_free(request->url);
    g_free(request);
}

static gboolean clean_text(const char *s, gsize max_bytes, glong max_chars) {
    if (!s || !*s || strlen(s) > max_bytes || !g_utf8_validate(s, -1, NULL)) return FALSE;
    gboolean visible = FALSE;
    for (; *s; s = g_utf8_next_char(s)) {
        gunichar c = g_utf8_get_char(s);
        if (--max_chars < 0 || !g_unichar_isprint(c) || c == 0x2028 || c == 0x2029) return FALSE;
        if (!g_unichar_isspace(c)) visible = TRUE;
    }
    return visible;
}

static gboolean valid_id(const char *id) {
    return id && *id && *id != '0' && strlen(id) <= 16 &&
           !id[strspn(id, "0123456789")] && g_ascii_strtoull(id, NULL, 10) <= MAX_ID;
}

static gboolean color_set(json_t *colors, guint32 rgb[6]) {
    static const char *fields[] = {"headColor", "torsoColor", "leftArmColor",
                                    "rightArmColor", "leftLegColor", "rightLegColor"};
    guint32 values[G_N_ELEMENTS(fields)];
    for (guint i = 0; i < G_N_ELEMENTS(fields); ++i) {
        const char *hex = json_string_value(json_object_get(colors, fields[i]));
        if (!hex) return FALSE;
        if (*hex == '#') ++hex;
        if (strlen(hex) != 6 || strspn(hex, "0123456789abcdefABCDEF") != 6) return FALSE;
        values[i] = (guint32)g_ascii_strtoull(hex, NULL, 16);
    }
    memcpy(rgb, values, sizeof values);
    return TRUE;
}

static gboolean read_item(BsWardrobeResult *out, json_t *record, gboolean avatar) {
    json_t *kind = json_object_get(record, "assetType");
    if (avatar) kind = json_object_get(kind, "id");
    else if (g_strcmp0(json_string_value(json_object_get(record, "itemType")), "Asset")) return TRUE;
    json_int_t type = json_integer_value(kind);
    if (type != 8 && (type < 41 || type > 47)) return TRUE;
    json_int_t id = json_integer_value(json_object_get(record, "id"));
    const char *name = json_string_value(json_object_get(record, "name"));
    if (id <= 0 || id > MAX_ID || !clean_text(name, sizeof out->items[0].name - 1, 255)) return TRUE;
    for (guint i = 0; i < out->count; ++i)
        if (out->items[i].id == id) return out->items[i].type == type;
    if (out->count >= G_N_ELEMENTS(out->items)) return FALSE;
    BsWardrobeItem *item = &out->items[out->count++];
    item->type = (int)type;
    item->id = id;
    g_strlcpy(item->name, name, sizeof item->name);
    return TRUE;
}

// Avoid passing deeply nested responses to a recursive JSON decoder. Only
// nesting is counted here. Jansson checks syntax, UTF-8 and duplicate keys.
static gboolean shallow(const Reply *reply) {
    gboolean quoted = FALSE;
    unsigned depth = 0;
    for (size_t i = 0; i < reply->size; ++i) {
        char c = reply->body[i];
        if (quoted && c == '\\') ++i;
        else if (c == '"') quoted = !quoted;
        else if (!quoted && (c == '[' || c == '{')) {
            if (++depth > 24) return FALSE;
        } else if (!quoted && (c == ']' || c == '}')) {
            if (!depth) return FALSE;
            --depth;
        }
    }
    return !depth && !quoted;
}

static BsWardrobeResult *parse(const Reply *reply, gboolean avatar) {
    if (!reply->size || reply->size > MAX_BODY || !shallow(reply)) return NULL;
    json_auto_t *json = json_loadb(reply->body, reply->size, JSON_REJECT_DUPLICATES, NULL);
    if (!json_is_object(json) || json_object_get(json, "error") || json_object_get(json, "errors")) return NULL;
    g_autofree BsWardrobeResult *out = g_new0(BsWardrobeResult, 1);
    json_t *model = avatar ? json_object_get(json, "avatarModel") : json;
    if (!json_is_object(model) || json_object_get(model, "error") || json_object_get(model, "errors")) return NULL;
    if (avatar) out->has_colors = color_set(json_object_get(model, "bodyColors"), out->rgb);
    json_t *items = json_object_get(model, avatar ? "assets" : "data");
    if (items && (!json_is_array(items) || json_array_size(items) > (avatar ? 128u : 10u))) return NULL;
    if (!items && !out->has_colors) return NULL;
    size_t i;
    json_t *item;
    json_array_foreach(items, i, item) {
        if (!json_is_object(item) || !read_item(out, item, avatar)) return NULL;
    }
    if (avatar && !out->has_colors && !out->count) return NULL;
    return g_steal_pointer(&out);
}

static size_t receive(char *chunk, size_t unit, size_t count, void *target) {
    Reply *reply = target;
    if (!unit || count > (MAX_BODY - reply->size) / unit) return 0;
    size_t bytes = unit * count;
    memcpy(reply->body + reply->size, chunk, bytes);
    reply->size += bytes;
    return bytes;
}

static int interrupted(void *data, curl_off_t total, curl_off_t done, curl_off_t up, curl_off_t sent) {
    (void)total; (void)done; (void)up; (void)sent;
    return g_cancellable_is_cancelled(data);
}

static gboolean is_json(const char *type) {
    if (!type || g_ascii_strncasecmp(type, "application/json", 16)) return FALSE;
    type += 16;
    type += strspn(type, " \t");
    return !*type || *type == ';';
}

static BsWardrobeResult *fetch(Request *request, GCancellable *cancel) {
    static gsize initialized;
    if (g_once_init_enter(&initialized))
        g_once_init_leave(&initialized, curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK ? 1 : 2);
    if (initialized != 1) return NULL;
    CURL *curl = curl_easy_init();
    if (!curl) return NULL;
    g_autofree Reply *reply = g_new0(Reply, 1);
    BsWardrobeResult *out = NULL;
    long status = 0;
    char *type = NULL;
#define SET(k, v) do { if (curl_easy_setopt(curl, CURLOPT_##k, v) != CURLE_OK) goto done; } while (0)
    SET(URL, request->url);
    SET(PROTOCOLS_STR, "https");
    SET(FOLLOWLOCATION, 0L);
    SET(PROXY, "");
    SET(SSL_VERIFYHOST, 2L);
    SET(SSL_VERIFYPEER, 1L);
    SET(NOSIGNAL, 1L);
    SET(CONNECTTIMEOUT, 5L);
    SET(TIMEOUT, 12L);
    SET(WRITEFUNCTION, receive);
    SET(WRITEDATA, reply);
    SET(NOPROGRESS, 0L);
    SET(XFERINFOFUNCTION, interrupted);
    SET(XFERINFODATA, cancel);
#undef SET
    if (!g_cancellable_is_cancelled(cancel) && curl_easy_perform(curl) == CURLE_OK &&
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status) == CURLE_OK && status == 200 &&
        curl_easy_getinfo(curl, CURLINFO_CONTENT_TYPE, &type) == CURLE_OK &&
        is_json(type) && !g_cancellable_is_cancelled(cancel))
        out = parse(reply, request->avatar);
done:
    curl_easy_cleanup(curl);
    return out;
}

static void worker(GTask *task, gpointer source, gpointer data, GCancellable *cancel) {
    (void)source;
    if (g_task_return_error_if_cancelled(task)) return;
    BsWardrobeResult *out = fetch(data, cancel);
    if (g_task_return_error_if_cancelled(task)) g_free(out);
    else if (out) g_task_return_pointer(task, out, g_free);
    else g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED,
                                 "Public Roblox data is unavailable or unsupported.");
}

static void start(gboolean avatar, const char *value, GCancellable *cancel,
                  GAsyncReadyCallback callback, gpointer data) {
    g_autoptr(GTask) task = g_task_new(NULL, cancel, callback, data);
    if (avatar ? !valid_id(value) : !clean_text(value, 256, 64)) {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT,
                                avatar ? "A valid Roblox user ID is required."
                                       : "Enter a search term of 1 to 64 characters.");
        return;
    }
    Request *request = g_new0(Request, 1);
    request->avatar = avatar;
    if (avatar) request->url = g_strconcat(AVATAR, value, "?selectionTypes=AvatarModel", NULL);
    else {
        g_autofree char *escaped = g_uri_escape_string(value, NULL, FALSE);
        request->url = g_strconcat(SEARCH, escaped, "&Limit=10", NULL);
    }
    g_task_set_task_data(task, request, request_free);
    g_task_run_in_thread(task, worker);
}

void bs_wardrobe_avatar(const char *id, GCancellable *cancel, GAsyncReadyCallback callback, gpointer data) {
    start(TRUE, id, cancel, callback, data);
}

void bs_wardrobe_search(const char *keyword, GCancellable *cancel, GAsyncReadyCallback callback, gpointer data) {
    start(FALSE, keyword, cancel, callback, data);
}

BsWardrobeResult *bs_wardrobe_finish(GAsyncResult *result, GError **error) {
    g_return_val_if_fail(g_task_is_valid(result, NULL), NULL);
    return g_task_propagate_pointer(G_TASK(result), error);
}
