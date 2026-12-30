// SPDX-License-Identifier: GPL-3.0-only
// Offline request construction. Force the RFC 7636 Appendix B bytes, failures,
// interrupted reads and partial reads through a linker-only randomness wrapper.
#include "account_request.h"
#include <errno.h>
#include <gio/gio.h>
#include <string.h>
#include <sys/random.h>

static const guint8 example[] = {
    116,24,223,180,151,153,224,37,79,250,96,125,216,173,187,186,
    22,212,37,77,105,214,191,240,91,88,5,88,83,132,141,121
};
static size_t offset;
static int fails, calls;
ssize_t __real_getrandom(void *, size_t, unsigned);
ssize_t __wrap_getrandom(void *data, size_t n, unsigned flags) {
    ++calls;
    if (fails == -1) return __real_getrandom(data, n, flags);
    if (calls == 1) { errno = EINTR; return -1; }
    if (calls == 3 && fails) {
        if (fails == 1) { errno = EIO; return -1; }
        return 0;
    }
    n = MIN(n, 7u);
    for (size_t i = 0; i < n; ++i, ++offset)
        ((guint8 *)data)[i] = offset < sizeof example ? example[offset] : 0xff;
    return (ssize_t)n;
}

static void check_ids(void) {
    g_autofree char *max = g_strnfill(64, '9');
    g_autofree char *long_id = g_strnfill(65, '9');
    g_assert_true(bs_client_id_valid(max));
    g_assert_true(bs_client_id_valid("1"));
    const char *invalid[] = { NULL, "", "0", "00", "01", "-1", "+1", "3 4", "1\n",
                              "１２３", "999&scope=admin", long_id };
    for (size_t i = 0; i < G_N_ELEMENTS(invalid); ++i) {
        g_autoptr(GError) error = NULL;
        g_assert_false(bs_client_id_valid(invalid[i]));
        g_assert_null(bs_request_new(invalid[i], &error));
        g_assert_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT);
        g_assert_null(strstr(error->message, "admin"));
    }
    g_assert_cmpint(calls, ==, 0);
    bs_request_free(NULL);
}

static void check_example(void) {
    g_autoptr(GError) error = NULL;
    BsRequest *r = bs_request_new("123456789012345678901234567", &error);
    g_assert_no_error(error);
    g_assert_nonnull(r);
    g_assert_cmpuint(offset, ==, 64);
    g_assert_cmpstr(r->verifier, ==, "dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk");
    g_assert_cmpstr(r->state, ==, "__________________________________________8");
    g_assert_null(strstr(r->url, r->verifier));
    g_assert_cmpstr(r->url, ==,
        "https://apis.roblox.com/oauth/v1/authorize?client_id=123456789012345678901234567"
        "&redirect_uri=http%3A%2F%2Flocalhost%3A53682%2Foauth%2Fcallback"
        "&response_type=code&scope=openid%20profile&prompt=select_account"
        "&state=__________________________________________8"
        "&code_challenge=E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM&code_challenge_method=S256");
    bs_request_free(r);
}

static void check_failure(void) {
    for (fails = 1; fails <= 2; ++fails) {
        g_autoptr(GError) error = NULL;
        calls = 0;
        g_assert_null(bs_request_new("123", &error));
        g_assert_error(error, G_IO_ERROR, G_IO_ERROR_FAILED);
        g_assert_cmpint(calls, ==, 3);
    }
}

static void check_fresh(void) {
    fails = -1;
    BsRequest *a = bs_request_new("123", NULL);
    BsRequest *b = bs_request_new("123", NULL);
    g_assert_nonnull(a);
    g_assert_nonnull(b);
    g_assert_true(strcmp(a->state, b->state) != 0 && strcmp(a->verifier, b->verifier) != 0);
    g_assert_true(strcmp(a->state, a->verifier) != 0 && !strstr(a->url, a->verifier));
    g_assert_cmpuint(strlen(a->verifier), ==, 43);
    g_assert_cmpuint(strlen(a->state), ==, 43);
    bs_request_free(a);
    bs_request_free(b);
}

int main(int argc, char **argv) {
    g_assert_cmpint(argc, ==, 2);
    if (!strcmp(argv[1], "ids")) check_ids();
    else if (!strcmp(argv[1], "example")) check_example();
    else if (!strcmp(argv[1], "failure")) check_failure();
    else if (!strcmp(argv[1], "fresh")) check_fresh();
    else return 1;
    return 0;
}
