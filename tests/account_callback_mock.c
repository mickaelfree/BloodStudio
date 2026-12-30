// SPDX-License-Identifier: GPL-3.0-only
#include "../studio/native/account_callback.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    BsCallback *listener;
    GMainLoop *loop;
    unsigned calls;
} Probe;

static void received(const char *code, const char *error, gpointer data) {
    Probe *probe = data;
    g_assert_cmpuint(++probe->calls, ==, 1);
    bs_callback_free(g_steal_pointer(&probe->listener));
    if (code && !error && !strcmp(code, "mock+code_1-2")) puts("OK");
    else if (!code && !g_strcmp0(error, "Roblox authorization was declined.")) puts("DENIED");
    else if (!code && !g_strcmp0(error, "Roblox authorization failed.")) puts("FAILED");
    else puts("UNEXPECTED");
    g_main_loop_quit(probe->loop);
}

int main(void) {
    Probe probe = {0};
    GError *error = NULL;
    g_assert_null(bs_callback_new("", received, &probe, &error));
    g_assert_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT);
    g_clear_error(&error);
    // Cancel an outstanding login and immediately rebind. A competing login
    // must not take over either of the loopback listeners.
    probe.listener = bs_callback_new("cancelled", received, &probe, &error);
    g_assert_no_error(error);
    g_assert_nonnull(probe.listener);
    bs_callback_free(probe.listener);
    probe.listener = bs_callback_new("mock-state", received, &probe, &error);
    g_assert_no_error(error);
    g_assert_nonnull(probe.listener);
    g_assert_null(bs_callback_new("other", received, &probe, &error));
    g_assert_nonnull(error);
    g_clear_error(&error);
    probe.loop = g_main_loop_new(NULL, FALSE);
    puts("READY");
    fflush(stdout);
    g_main_loop_run(probe.loop);
    while (g_main_context_iteration(NULL, FALSE)) {}
    g_assert_cmpuint(probe.calls, ==, 1);
    g_main_loop_unref(probe.loop);
    return 0;
}
