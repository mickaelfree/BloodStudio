// SPDX-License-Identifier: GPL-3.0-only
// No HTTP calls. Link-time wrappers reject any option outside the GET policy.
#include <stdarg.h>
#include "../studio/native/wardrobe_api.c"

#define COLORS "\"bodyColors\":{\"headColor\":\"000000\",\"torsoColor\":\"#ffffff\"," \
               "\"leftArmColor\":\"aBCdEF\",\"rightArmColor\":\"12ff00\"," \
               "\"leftLegColor\":\"001122\",\"rightLegColor\":\"ad0088\"}"
#define HAT "{\"id\":880011223344,\"name\":\"Blue Cap\",\"assetType\":{\"id\":8}}"
#define PROFILE "{\"avatarModel\":{" COLORS ",\"assets\":[" HAT "," HAT ",{\"assetType\":{\"id\":11}}]}}"
#define RESULT "{\"itemType\":\"Asset\",\"assetType\":41,\"id\":390010202020,\"name\":\"Étincelle\"}"
#define CATALOG "{\"data\":[" RESULT ",{\"itemType\":\"Bundle\",\"assetType\":41,\"id\":2,\"name\":\"X\"}]}"

typedef enum { OK, HTTP_302, DENIED, BUSY, BAD_TYPE, CANCEL, TIMED_OUT, LARGE, INVALID_BODY } Mode;
static struct {
    Mode mode;
    const char *expected;
    GThread *owner;
    unsigned calls;
    gboolean https, no_proxy, no_redirect, verify_host, verify_peer, no_signal, progress, url;
    long connect_timeout, timeout;
    curl_write_callback write;
    curl_xferinfo_callback interrupt;
    GCancellable *cancel;
    Reply *reply;
} mock;

CURLcode __wrap_curl_easy_setopt(CURL *curl, CURLoption option, ...) {
    g_assert_nonnull(curl);
    va_list ap;
    va_start(ap, option);
    switch (option) {
    case CURLOPT_URL: g_assert_cmpstr(va_arg(ap, char *), ==, mock.expected); mock.url = TRUE; break;
    case CURLOPT_PROTOCOLS_STR: mock.https = !strcmp(va_arg(ap, char *), "https"); break;
    case CURLOPT_PROXY: mock.no_proxy = !strcmp(va_arg(ap, char *), ""); break;
    case CURLOPT_FOLLOWLOCATION: mock.no_redirect = va_arg(ap, long) == 0; break;
    case CURLOPT_SSL_VERIFYHOST: mock.verify_host = va_arg(ap, long) == 2; break;
    case CURLOPT_SSL_VERIFYPEER: mock.verify_peer = va_arg(ap, long) == 1; break;
    case CURLOPT_NOSIGNAL: mock.no_signal = va_arg(ap, long) == 1; break;
    case CURLOPT_CONNECTTIMEOUT: mock.connect_timeout = va_arg(ap, long); break;
    case CURLOPT_TIMEOUT: mock.timeout = va_arg(ap, long); break;
    case CURLOPT_WRITEFUNCTION: mock.write = va_arg(ap, curl_write_callback); break;
    case CURLOPT_WRITEDATA: mock.reply = va_arg(ap, Reply *); break;
    case CURLOPT_NOPROGRESS: mock.progress = va_arg(ap, long) == 0; break;
    case CURLOPT_XFERINFOFUNCTION: mock.interrupt = va_arg(ap, curl_xferinfo_callback); break;
    case CURLOPT_XFERINFODATA: mock.cancel = va_arg(ap, GCancellable *); break;
    default: g_assert_not_reached();
    }
    va_end(ap);
    return CURLE_OK;
}

CURLcode __wrap_curl_easy_getinfo(CURL *curl, CURLINFO what, ...) {
    g_assert_nonnull(curl);
    va_list ap;
    va_start(ap, what);
    switch (what) {
    case CURLINFO_RESPONSE_CODE:
        *va_arg(ap, long *) = mock.mode == HTTP_302 ? 302 : mock.mode == DENIED ? 403 :
                              mock.mode == BUSY ? 429 : 200;
        break;
    case CURLINFO_CONTENT_TYPE:
        *va_arg(ap, char **) = mock.mode == BAD_TYPE ? "application/jsonp" : "Application/JSON; charset=utf-8";
        break;
    default: g_assert_not_reached();
    }
    va_end(ap);
    return CURLE_OK;
}

CURLcode __wrap_curl_easy_perform(CURL *curl) {
    g_assert_nonnull(curl);
    g_assert_true(g_thread_self() != mock.owner);
    g_assert_true(mock.url && mock.https && mock.no_proxy && mock.no_redirect);
    g_assert_true(mock.verify_host && mock.verify_peer && mock.no_signal && mock.progress);
    g_assert_true(mock.connect_timeout > 0 && mock.connect_timeout <= 5 && mock.timeout > 0 && mock.timeout <= 12);
    g_assert_nonnull(mock.write);
    g_assert_nonnull(mock.reply);
    g_assert_nonnull(mock.interrupt);
    g_assert_false(mock.interrupt(mock.cancel, 0, 0, 0, 0));
    g_assert_cmpuint(++mock.calls, ==, 1);
    if (mock.mode == CANCEL) {
        g_cancellable_cancel(mock.cancel);
        g_assert_true(mock.interrupt(mock.cancel, 0, 0, 0, 0));
        return CURLE_ABORTED_BY_CALLBACK;
    }
    if (mock.mode == TIMED_OUT) return CURLE_OPERATION_TIMEDOUT;
    if (mock.mode == LARGE) {
        g_assert_cmpuint(mock.write("x", G_MAXSIZE, 2, mock.reply), ==, 0);
        g_assert_cmpuint(mock.write("x", 1, MAX_BODY + 1, mock.reply), ==, 0);
        return CURLE_WRITE_ERROR;
    }
    char *json = mock.mode == INVALID_BODY ? "{\"error\":\"private-response\"}" :
                 g_str_has_prefix(mock.expected, AVATAR) ? PROFILE : CATALOG;
    size_t rest = strlen(json) - 3;
    g_assert_cmpuint(mock.write(json, 1, 3, mock.reply), ==, 3);
    g_assert_cmpuint(mock.write(json + 3, 1, rest, mock.reply), ==, rest);
    return CURLE_OK;
}

typedef struct {
    GCancellable *cancel;
    gboolean done;
    BsWardrobeResult *result;
    GError *error;
} Trace;

static void finished(GObject *source, GAsyncResult *res, gpointer data) {
    Trace *trace = data;
    g_assert_null(source);
    g_assert_true(g_thread_self() == mock.owner);
    g_assert_false(trace->done);
    g_assert_true(g_task_get_cancellable(G_TASK(res)) == trace->cancel);
    trace->result = bs_wardrobe_finish(res, &trace->error);
    trace->done = TRUE;
}

static void exercise(Mode mode, gboolean avatar, const char *term, const char *expected, gboolean pre_cancel) {
    memset(&mock, 0, sizeof mock);
    mock.expected = expected;
    mock.owner = g_thread_self();
    mock.mode = mode;
    g_autoptr(GCancellable) cancel = g_cancellable_new();
    Trace trace = {.cancel = cancel};
    if (pre_cancel) g_cancellable_cancel(cancel);
    char *input = g_strdup(term);
    if (avatar) bs_wardrobe_avatar(input, cancel, finished, &trace);
    else bs_wardrobe_search(input, cancel, finished, &trace);
    g_free(input);
    g_assert_false(trace.done);
    while (!trace.done) g_main_context_iteration(NULL, TRUE);
    g_assert_cmpuint(mock.calls, ==, expected && !pre_cancel ? 1 : 0);
    if (expected && mode == OK && !pre_cancel) {
        g_assert_no_error(trace.error);
        g_assert_nonnull(trace.result);
        g_assert_cmpuint(trace.result->count, ==, 1);
        g_assert_cmpint(trace.result->has_colors, ==, avatar);
        BsWardrobeItem *item = &trace.result->items[0];
        g_assert_cmpint(item->id, ==, avatar ? 880011223344 : 390010202020);
        g_assert_cmpint(item->type, ==, avatar ? 8 : 41);
        g_assert_cmpstr(item->name, ==, avatar ? "Blue Cap" : "Étincelle");
        if (avatar) {
            guint32 colors[] = {0, 0xffffff, 0xabcdef, 0x12ff00, 0x001122, 0xad0088};
            g_assert_cmpmem(trace.result->rgb, sizeof colors, colors, sizeof colors);
        }
        g_free(trace.result);
    } else {
        g_assert_null(trace.result);
        int code = pre_cancel || mode == CANCEL ? G_IO_ERROR_CANCELLED :
                   expected ? G_IO_ERROR_FAILED : G_IO_ERROR_INVALID_ARGUMENT;
        g_assert_error(trace.error, G_IO_ERROR, code);
        g_assert_null(strstr(trace.error->message, "private-response"));
        g_assert_null(strstr(trace.error->message, "roblox.com"));
        g_assert_null(strstr(trace.error->message, "9876543210"));
        g_clear_error(&trace.error);
    }
}

static BsWardrobeResult *decode(const char *text, gboolean avatar) {
    g_autofree Reply *reply = g_new0(Reply, 1);
    g_autofree char *wrapper = avatar ? g_strconcat("{\"avatarModel\":", text, "}", NULL) : NULL;
    if (avatar) text = wrapper;
    g_assert_cmpuint(receive((char *)text, 1, strlen(text), reply), ==, strlen(text));
    return parse(reply, avatar);
}

static void test_data(void) {
    g_autofree Reply *legacy = g_new0(Reply, 1);
    const char old[] = "{\"assets\":[" HAT "]}";
    receive((char *)old, 1, sizeof old - 1, legacy);
    g_assert_null(parse(legacy, TRUE));
    g_autofree BsWardrobeResult *bare = decode("{" COLORS "}", TRUE);
    g_assert_nonnull(bare);
    g_assert_true(bare->has_colors);
    g_assert_cmpuint(bare->count, ==, 0);
    g_autofree BsWardrobeResult *partial = decode("{\"bodyColors\":{\"headColor\":\"ffaa00\"},"
                                                  "\"assets\":[" HAT "]}", TRUE);
    g_assert_nonnull(partial);
    g_assert_false(partial->has_colors);
    g_assert_cmpuint(partial->rgb[0], ==, 0);
    g_assert_cmpuint(partial->count, ==, 1);
    g_autofree BsWardrobeResult *skip = decode("{\"data\":[{\"itemType\":\"Asset\",\"name\":\"a\\nb\","
        "\"id\":21,\"assetType\":8},{\"itemType\":\"Asset\",\"name\":\"bad\",\"id\":9007199254740992,"
        "\"assetType\":8},{\"itemType\":\"Asset\",\"id\":5,\"name\":\"X\",\"assetType\":12}]}", FALSE);
    g_assert_nonnull(skip);
    g_assert_cmpuint(skip->count, ==, 0);
    const char *bad[] = {
        "", "{}", "[]", "{\"assets\":{}}", "{\"assets\":[null]}", "{\"assets\":[]}",
        "{\"errors\":[],\"assets\":[" HAT "]}", "{\"assets\":[],\"assets\":[" HAT "]}",
        "{\"assets\":[" HAT ",{\"id\":880011223344,\"name\":\"Conflict\",\"assetType\":{\"id\":43}}]}",
        "{\"assets\":[" HAT "]}extra", "{\"assets\":[" HAT "],\"x\":\"\\u0000\"}"
    };
    for (guint i = 0; i < G_N_ELEMENTS(bad); ++i) g_assert_null(decode(bad[i], TRUE));
    GString *many = g_string_new("{\"assets\":[");
    for (unsigned i = 1; i <= 33; ++i) {
        g_string_append_printf(many, "%s{\"id\":%u,\"name\":\"Mock\",\"assetType\":{\"id\":%u}}",
                               i == 1 ? "" : ",", i, i%8 ? 40 + i%8 : 8);
        if (i == 32) {
            g_autofree char *full = g_strconcat(many->str, "]}", NULL);
            g_autofree BsWardrobeResult *bounded = decode(full, TRUE);
            g_assert_nonnull(bounded);
            g_assert_cmpuint(bounded->count, ==, 32);
        }
    }
    g_string_append(many, "]}");
    g_assert_null(decode(many->str, TRUE));
    g_string_assign(many, "{\"data\":[],\"x\":");
    for (unsigned i = 0; i < 24; ++i) g_string_append_c(many, '[');
    for (unsigned i = 0; i < 24; ++i) g_string_append_c(many, ']');
    g_string_append_c(many, '}');
    g_assert_null(decode(many->str, FALSE));
    g_string_free(many, TRUE);
}

int main(int argc, char **argv) {
    g_assert_cmpint(argc, ==, 2);
    const char *avatar = "https://avatar.roblox.com/v4/avatar/users/9876543210?selectionTypes=AvatarModel";
    if (!strcmp(argv[1], "success")) {
        exercise(OK, TRUE, "9876543210", avatar, FALSE);
        exercise(OK, FALSE, "Été &/?=#+%", "https://catalog.roblox.com/v1/search/items/details?"
                 "Category=11&Keyword=%C3%89t%C3%A9%20%26%2F%3F%3D%23%2B%25&Limit=10", FALSE);
    } else if (!strcmp(argv[1], "unsafe")) {
        const char *ids[] = {NULL,"","0","00","02","+12","-1","1?","2/3","1\n","9007199254740992"};
        const char *terms[] = {NULL,"","    ","\n","xy\t","\xff","\u202eabc",
                               "01234567890123456789012345678901234567890123456789012345678901234"};
        for (guint i = 0; i < G_N_ELEMENTS(ids); ++i) exercise(OK, TRUE, ids[i], NULL, FALSE);
        for (guint i = 0; i < G_N_ELEMENTS(terms); ++i) exercise(OK, FALSE, terms[i], NULL, FALSE);
    } else if (!strcmp(argv[1], "network")) {
        for (Mode mode = HTTP_302; mode <= INVALID_BODY; ++mode)
            exercise(mode, TRUE, "9876543210", avatar, FALSE);
        exercise(OK, TRUE, "9876543210", avatar, TRUE);
    } else if (!strcmp(argv[1], "data")) test_data();
    else g_assert_not_reached();
    return 0;
}
