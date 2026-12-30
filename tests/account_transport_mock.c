// SPDX-License-Identifier: GPL-3.0-only
// Intercept all transfers at link time. Never contact Roblox or start a browser.
#include "../studio/native/account_transport.c"
#include <stdarg.h>

#define CLIENT "123456789012345678901234567"
#define CODE "mock&=+/?!"
#define VERIFIER "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-._~"
#define SECRET "mock.payload_access~+/=="
#define TOKEN "{\"access_token\":\"" SECRET "\",\"token_type\":\"Bearer\",\"expires_in\":899," \
              "\"scope\":\"openid profile\",\"refresh_token\":\"mock-unused\"}"
#define INFO "{\"sub\":\"1234567890\",\"preferred_username\":\"Pilot_2\",\"name\":\"Élodie\"}"

typedef enum { NORMAL, CANCEL, TIMEOUT, REDIRECT, REJECT, NOT_JSON, TOO_LARGE, EXPIRE } Mode;
static struct {
    Mode mode;
    const char *body;
} replies[2];
static unsigned calls;
static gint64 now;
static struct {
    const char *url, *form;
    struct curl_slist *headers;
    curl_write_callback write;
    Response *response;
    curl_xferinfo_callback progress;
    GCancellable *cancel;
    gboolean https, no_proxy, no_redirect, verify_host, verify_peer, no_signal, check_progress;
    long connect_timeout, timeout;
} req;

gint64 __wrap_g_get_monotonic_time(void) { return now; }

CURLcode __wrap_curl_easy_setopt(CURL *curl, CURLoption option, ...) {
    g_assert_nonnull(curl);
    va_list ap;
    va_start(ap, option);
    switch (option) {
    case CURLOPT_URL: req.url = va_arg(ap, char *); break;
    case CURLOPT_PROTOCOLS_STR: req.https = !strcmp(va_arg(ap, char *), "https"); break;
    case CURLOPT_PROXY: req.no_proxy = !strcmp(va_arg(ap, char *), ""); break;
    case CURLOPT_FOLLOWLOCATION: req.no_redirect = va_arg(ap, long) == 0; break;
    case CURLOPT_SSL_VERIFYHOST: req.verify_host = va_arg(ap, long) == 2; break;
    case CURLOPT_SSL_VERIFYPEER: req.verify_peer = va_arg(ap, long) == 1; break;
    case CURLOPT_NOSIGNAL: req.no_signal = va_arg(ap, long) == 1; break;
    case CURLOPT_CONNECTTIMEOUT: req.connect_timeout = va_arg(ap, long); break;
    case CURLOPT_TIMEOUT: req.timeout = va_arg(ap, long); break;
    case CURLOPT_WRITEFUNCTION: req.write = va_arg(ap, curl_write_callback); break;
    case CURLOPT_WRITEDATA: req.response = va_arg(ap, Response *); break;
    case CURLOPT_NOPROGRESS: req.check_progress = va_arg(ap, long) == 0; break;
    case CURLOPT_XFERINFOFUNCTION: req.progress = va_arg(ap, curl_xferinfo_callback); break;
    case CURLOPT_XFERINFODATA: req.cancel = va_arg(ap, GCancellable *); break;
    case CURLOPT_POSTFIELDS: req.form = va_arg(ap, const char *); break;
    case CURLOPT_HTTPHEADER: req.headers = va_arg(ap, struct curl_slist *); break;
    default: g_assert_not_reached();
    }
    va_end(ap);
    return CURLE_OK;
}

CURLcode __wrap_curl_easy_getinfo(CURL *curl, CURLINFO what, ...) {
    g_assert_nonnull(curl);
    Mode mode = replies[calls - 1].mode;
    va_list ap;
    va_start(ap, what);
    switch (what) {
    case CURLINFO_RESPONSE_CODE:
        *va_arg(ap, long *) = mode == REDIRECT ? 302 : mode == REJECT ? 401 : 200;
        break;
    case CURLINFO_CONTENT_TYPE:
        *va_arg(ap, char **) = mode == NOT_JSON ? "application/json extra" : "Application/JSON; charset=utf-8";
        break;
    default: g_assert_not_reached();
    }
    va_end(ap);
    return CURLE_OK;
}

CURLcode __wrap_curl_easy_perform(CURL *curl) {
    g_assert_nonnull(curl);
    g_assert_cmpuint(calls, <, G_N_ELEMENTS(replies));
    g_assert_true(req.https && req.no_proxy && req.no_redirect && req.verify_host && req.verify_peer);
    g_assert_true(req.no_signal && req.check_progress);
    g_assert_true(req.connect_timeout > 0 && req.connect_timeout <= 5 && req.timeout > 0 && req.timeout <= 12);
    g_assert_nonnull(req.response);
    g_assert_nonnull(req.write);
    g_assert_nonnull(req.progress);
    g_assert_false(req.progress(req.cancel, 0, 0, 0, 0));
    if (!calls) {
        g_assert_cmpstr(req.url, ==, "https://apis.roblox.com/oauth/v1/token");
        g_assert_null(req.headers);
        g_assert_cmpstr(req.form, ==, "grant_type=authorization_code&client_id=" CLIENT
            "&code=mock%26%3D%2B%2F%3F%21&code_verifier=" VERIFIER
            "&redirect_uri=http%3A%2F%2Flocalhost%3A53682%2Foauth%2Fcallback");
    } else {
        g_assert_cmpstr(req.url, ==, "https://apis.roblox.com/oauth/v1/userinfo");
        g_assert_null(req.form);
        g_assert_nonnull(req.headers);
        g_assert_null(req.headers->next);
        g_assert_cmpstr(req.headers->data, ==, "Authorization: Bearer " SECRET);
    }
    Mode mode = replies[calls].mode;
    char *body = (char *)replies[calls++].body;
    if (mode == CANCEL) {
        g_cancellable_cancel(req.cancel);
        g_assert_true(req.progress(req.cancel, 0, 0, 0, 0));
        return CURLE_ABORTED_BY_CALLBACK;
    }
    if (mode == TIMEOUT) return CURLE_OPERATION_TIMEDOUT;
    if (mode == EXPIRE) now += 900 * G_TIME_SPAN_SECOND;
    if (mode == TOO_LARGE) {
        static char bytes[65536];
        g_assert_cmpuint(req.write(bytes, 1, sizeof(bytes), req.response), ==, sizeof(bytes));
        g_assert_cmpuint(req.write(bytes, 1, 1, req.response), ==, 0);
        return CURLE_WRITE_ERROR;
    }
    // A real response can span several callbacks, even inside a UTF-8 sequence.
    for (; *body; body++) g_assert_cmpuint(req.write(body, 1, 1, req.response), ==, 1);
    memset(&req, 0, sizeof(req));
    return CURLE_OK;
}

static void reset(void) {
    calls = 0;
    now = 42 * G_TIME_SPAN_SECOND;
    memset(&req, 0, sizeof(req));
    replies[0].mode = replies[1].mode = NORMAL;
    replies[0].body = TOKEN;
    replies[1].body = INFO;
}

static void failure(const char *client, const char *code, const char *verifier, unsigned expected,
                    int error_code) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GCancellable) cancel = g_cancellable_new();
    if (!expected && error_code == G_IO_ERROR_CANCELLED) g_cancellable_cancel(cancel);
    g_assert_null(bs_fetch_profile(client, code, verifier, cancel, &error));
    g_assert_cmpuint(calls, ==, expected);
    g_assert_error(error, G_IO_ERROR, error_code);
    g_assert_null(strstr(error->message, "mock"));
    g_assert_null(strstr(error->message, CLIENT));
    g_assert_null(strstr(error->message, VERIFIER));
}

static void inputs(void) {
    reset();
    g_autofree char *long_input = g_strnfill(4097, '1');
    const char *invalid[] = { NULL, "", "0", "01234", "client", "3&4", long_input };
    for (unsigned i = 0; i < G_N_ELEMENTS(invalid); ++i)
        failure(invalid[i], CODE, VERIFIER, 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, NULL, VERIFIER, 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, "", VERIFIER, 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, "mock\r\n", VERIFIER, 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, long_input, VERIFIER, 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, CODE, NULL, 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, CODE, "short", 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, CODE, VERIFIER "/", 0, G_IO_ERROR_INVALID_ARGUMENT);
    failure(CLIENT, CODE, long_input, 0, G_IO_ERROR_INVALID_ARGUMENT);
}

static void success(void) {
    for (int i = 0; i < 2; ++i) {
        reset();
        if (i) {
            replies[0].body = "{\"access_token\":\"" SECRET "\",\"token_type\":\"bearer\",\"expires_in\":86400}";
            replies[1].body = "{\"sub\":\"1234567890\",\"preferred_username\":\"Pilot_2\",\"nickname\":\"Élodie\"}";
        }
        g_autoptr(GError) error = NULL;
        BsProfile *p = bs_fetch_profile(CLIENT, CODE, VERIFIER, NULL, &error);
        g_assert_no_error(error);
        g_assert_nonnull(p);
        g_assert_cmpuint(calls, ==, 2);
        g_assert_cmpstr(p->id, ==, "1234567890");
        g_assert_cmpstr(p->username, ==, "Pilot_2");
        g_assert_cmpstr(p->display, ==, "Élodie");
        g_assert_cmpint(p->expires_at, ==, now + (i ? 900 : 899) * G_TIME_SPAN_SECOND);
        bs_profile_free(p);
    }
}

static void network(void) {
    reset();
    failure(CLIENT, CODE, VERIFIER, 0, G_IO_ERROR_CANCELLED);
    for (unsigned step = 0; step < 2; ++step) {
        for (Mode mode = CANCEL; mode <= TOO_LARGE; ++mode) {
            reset();
            replies[step].mode = mode;
            failure(CLIENT, CODE, VERIFIER, step + 1,
                    mode == CANCEL ? G_IO_ERROR_CANCELLED : G_IO_ERROR_FAILED);
        }
        const char *invalid[] = {"[]", "mock", "{\"error\":\"mock\"}", "{\"a\":1,\"a\":2}"};
        for (unsigned i = 0; i < G_N_ELEMENTS(invalid); ++i) {
            reset();
            replies[step].body = invalid[i];
            failure(CLIENT, CODE, VERIFIER, step + 1, G_IO_ERROR_FAILED);
        }
    }
    reset();
    replies[1].mode = EXPIRE;
    failure(CLIENT, CODE, VERIFIER, 2, G_IO_ERROR_INVALID_DATA);
}

static void tokens(void) {
    const char *invalid[] = {
        "{}",
        "{\"access_token\":\"mock\\r\\n\",\"token_type\":\"Bearer\",\"expires_in\":2}",
        "{\"access_token\":\"mock=x\",\"token_type\":\"Bearer\",\"expires_in\":2}",
        "{\"access_token\":\"mock\",\"token_type\":\"Basic\",\"expires_in\":2}",
        "{\"access_token\":\"mock\",\"token_type\":\"Bearer\",\"expires_in\":0}",
        "{\"access_token\":\"mock\",\"token_type\":\"Bearer\",\"expires_in\":\"2\"}",
        "{\"access_token\":\"mock\",\"token_type\":\"Bearer\",\"expires_in\":2,\"scope\":\"openid\"}",
        "{\"access_token\":\"mock\",\"token_type\":\"Bearer\",\"expires_in\":2,\"scope\":\"openid profile email\"}"
    };
    for (unsigned i = 0; i < G_N_ELEMENTS(invalid); ++i) {
        reset();
        replies[0].body = invalid[i];
        failure(CLIENT, CODE, VERIFIER, 1, G_IO_ERROR_INVALID_DATA);
    }
}

static void identity(void) {
    const char *invalid[] = {
        "{}", "{\"sub\":123,\"preferred_username\":\"Pilot_2\",\"name\":\"mock\"}",
        "{\"sub\":\"0\",\"preferred_username\":\"Pilot_2\",\"name\":\"mock\"}",
        "{\"sub\":\"0123\",\"preferred_username\":\"Pilot_2\",\"name\":\"mock\"}",
        "{\"sub\":\"9223372036854775808\",\"preferred_username\":\"Pilot_2\",\"name\":\"mock\"}",
        "{\"sub\":\"1\",\"preferred_username\":\"Pilot_2\"}",
        "{\"sub\":\"1\",\"preferred_username\":\"Pilot_2\",\"name\":3,\"nickname\":\"mock\"}",
        "{\"sub\":\"1\",\"preferred_username\":\"\",\"name\":\"mock\"}",
        "{\"sub\":\"1\",\"preferred_username\":\"Pilot_2\",\"name\":\"   \"}",
        "{\"sub\":\"1\",\"preferred_username\":\"Pilot_2\",\"name\":\"mock\\n\"}",
        "{\"sub\":\"1\",\"preferred_username\":\"Pilot_2\",\"name\":\"mock\\u202e\"}"
    };
    for (unsigned i = 0; i < G_N_ELEMENTS(invalid); ++i) {
        reset();
        replies[1].body = invalid[i];
        failure(CLIENT, CODE, VERIFIER, 2, G_IO_ERROR_INVALID_DATA);
    }
}

int main(int argc, char **argv) {
    g_assert_cmpint(argc, ==, 2);
    if (!strcmp(argv[1], "inputs")) inputs();
    else if (!strcmp(argv[1], "success")) success();
    else if (!strcmp(argv[1], "network")) network();
    else if (!strcmp(argv[1], "tokens")) tokens();
    else if (!strcmp(argv[1], "identity")) identity();
    else g_assert_not_reached();
    return 0;
}
