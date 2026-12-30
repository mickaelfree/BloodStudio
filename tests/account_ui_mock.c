// SPDX-License-Identifier: GPL-3.0-only
// Real GTK signals, request construction, task dispatch and profile disposal.
// Mock all boundaries that would launch a browser, bind a port or contact Roblox.
#include "../studio/native/account.c"
#include <curl/curl.h>

#define CLIENT "1234567890123456789"
#define CODE "mock-auth-code"
#define LABEL(w) gtk_label_get_text(GTK_LABEL(w))
#define CLICK(w) g_signal_emit_by_name(w, "clicked")
#define WAIT_UNTIL(condition) do { \
    gint64 deadline = g_get_monotonic_time() + 4 * G_TIME_SPAN_SECOND; \
    while (!(condition) && g_get_monotonic_time() < deadline) { \
        if (!g_main_context_iteration(NULL, FALSE)) g_usleep(1000); \
    } \
    g_assert_true(condition); \
} while (0)

struct BsCallback {
    BsCodeHandler ready;
    gpointer data;
};

static gboolean port_blocked, browser_fails;
static unsigned launches, pending, listening;
static char *last_uri;
static GThread *main_thread;
static GAsyncQueue *replies;
static int received, disposed;
enum { SUCCESS = 1, FAILURE };

BsCallback *bs_callback_new(const char *state, BsCodeHandler ready, gpointer data, GError **error) {
    g_assert_true(g_thread_self() == main_thread);
    g_assert_cmpuint(listening, ==, 0);
    g_assert_cmpstr(state, ==, account.request->state);
    g_assert_cmpuint(strlen(state), ==, 43);
    if (port_blocked) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_ADDRESS_IN_USE, "mock-bind-error");
        return NULL;
    }
    listening++;
    BsCallback *cb = g_new(BsCallback, 1);
    *cb = (BsCallback){ready, data};
    return cb;
}

void bs_callback_free(BsCallback *cb) {
    g_assert_cmpuint(listening, ==, 1);
    g_assert_true(g_thread_self() == main_thread);
    listening--;
    g_free(cb);
}

void __wrap_gtk_uri_launcher_launch(GtkUriLauncher *launcher, GtkWindow *owner, GCancellable *cancel,
                                    GAsyncReadyCallback callback, gpointer data) {
    g_assert_true(owner == account.owner);
    g_assert_true(g_thread_self() == main_thread);
    launches++;
    pending++;
    g_free(last_uri);
    last_uri = g_strdup(gtk_uri_launcher_get_uri(launcher));
    if (cancel) {
        g_assert_cmpuint(listening, ==, 1);
        g_assert_true(cancel == account.attempt);
        g_assert_cmpstr(last_uri, ==, account.request->url);
        g_assert_true(g_str_has_prefix(last_uri, "https://apis.roblox.com/oauth/v1/authorize?"));
        g_assert_nonnull(strstr(last_uri, "client_id=" CLIENT "&"));
        g_assert_nonnull(strstr(last_uri, "scope=openid%20profile"));
        g_assert_nonnull(strstr(last_uri, account.request->state));
        g_assert_nonnull(strstr(last_uri, "code_challenge_method=S256"));
        g_assert_null(strstr(last_uri, account.request->verifier));
        g_object_set_data_full(G_OBJECT(cancel), "expected-verifier", g_strdup(account.request->verifier), g_free);
    }
    g_autoptr(GTask) task = g_task_new(launcher, cancel, callback, data);
    g_task_return_boolean(task, !browser_fails);
}

gboolean __wrap_gtk_uri_launcher_launch_finish(GtkUriLauncher *launcher, GAsyncResult *result, GError **error) {
    g_assert_true(g_task_is_valid(result, launcher));
    g_assert_cmpuint(pending, >, 0);
    pending--;
    return g_task_propagate_boolean(G_TASK(result), error);
}

CURLcode __wrap_curl_easy_perform(CURL *curl) {
    (void)curl;
    g_assert_not_reached();
}

static void attempt_disposed(gpointer data, GObject *obj) {
    (void)data; (void)obj;
    g_atomic_int_inc(&disposed);
}

BsProfile *__wrap_bs_fetch_profile(const char *id, const char *code, const char *verifier,
                                   GCancellable *cancel, GError **error) {
    g_assert_true(g_thread_self() != main_thread);
    g_assert_cmpstr(id, ==, CLIENT);
    g_assert_cmpstr(code, ==, CODE);
    g_assert_cmpstr(verifier, ==, g_object_get_data(G_OBJECT(cancel), "expected-verifier"));
    g_object_weak_ref(G_OBJECT(cancel), attempt_disposed, NULL);
    g_atomic_int_inc(&received);
    int reply = GPOINTER_TO_INT(g_async_queue_timeout_pop(replies, 5 * G_TIME_SPAN_SECOND));
    if (reply == FAILURE) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Profile unavailable.");
        return NULL;
    }
    g_assert_cmpint(reply, ==, SUCCESS);
    // Deliberately return success even after cancellation to exercise stale tasks.
    BsProfile *p = g_new(BsProfile, 1);
    *p = (BsProfile){g_strdup("4321"), g_strdup("MockPilot"), g_strdup("Mock Captain"),
                     g_get_monotonic_time() + 120 * G_TIME_SPAN_SECOND};
    return p;
}

static void check_out(void) {
    g_assert_null(account.profile);
    g_assert_null(bs_account_user_id());
    g_assert_null(account.listener);
    g_assert_null(account.attempt);
    g_assert_null(account.request);
    g_assert_cmpuint(account.timer, ==, 0);
    g_assert_cmpuint(listening, ==, 0);
    g_assert_cmpstr(LABEL(account.badge), ==, gtk_widget_get_visible(account.notice) ? "Retry" : "Sign in");
    g_assert_false(gtk_widget_has_css_class(account.button, "connected"));
}

static void open_menu(void) {
    GtkWindow *window = GTK_WINDOW(gtk_window_new());
    gtk_window_set_default_size(window, 720, 600);
    GtkWidget *button = bs_account_button(window, gtk_image_new());
    gtk_widget_set_halign(button, GTK_ALIGN_END);
    gtk_window_set_child(window, button);
    gtk_window_present(window);
    WAIT_UNTIL(gtk_widget_get_mapped(button));
    bs_open_account();
    WAIT_UNTIL(bs_account_visible());
    check_out();
}

static void close_menu(void) {
    GtkWindow *window = account.owner;
    bs_account_close();
    gtk_window_destroy(window);
    WAIT_UNTIL(!pending);
    g_assert_false(bs_account_visible());
    g_assert_cmpuint(listening, ==, 0);
    g_assert_null(account.profile);
    g_assert_null(bs_account_user_id());
    g_assert_null(account.attempt);
    g_assert_cmpuint(account.timer, ==, 0);
}

static void waiting(void) {
    g_assert_cmpuint(listening, ==, 1);
    g_assert_nonnull(account.listener);
    g_assert_nonnull(account.attempt);
    g_assert_nonnull(account.request);
    g_assert_null(account.profile);
    g_assert_null(bs_account_user_id());
    g_assert_cmpuint(account.timer, >, 0);
    g_assert_cmpstr(LABEL(account.badge), ==, "Waiting…");
    g_assert_cmpstr(LABEL(account.heading), ==, "Waiting for Roblox…");
    g_assert_cmpstr(gtk_button_get_label(GTK_BUTTON(account.primary)), ==, "Cancel");
    g_assert_false(gtk_widget_get_visible(account.secondary));
    g_assert_false(gtk_widget_get_visible(account.setup));
    WAIT_UNTIL(!pending);
}

static void submit_code(void) {
    CLICK(account.primary);
    waiting();
    int next = g_atomic_int_get(&received) + 1;
    account.listener->ready(CODE, NULL, account.listener->data);
    g_assert_cmpuint(listening, ==, 0);
    g_assert_null(account.listener);
    g_assert_null(account.request);
    g_assert_cmpstr(LABEL(account.heading), ==, "Signing in…");
    WAIT_UNTIL(g_atomic_int_get(&received) == next);
}

static void resolve(int response) {
    g_async_queue_push(replies, GINT_TO_POINTER(response));
    WAIT_UNTIL(g_atomic_int_get(&disposed) == g_atomic_int_get(&received));
}

static void expire(void) {
    GSource *timer = g_main_context_find_source_by_id(NULL, account.timer);
    g_assert_nonnull(timer);
    g_source_set_ready_time(timer, 0);
    WAIT_UNTIL(!account.timer);
    check_out();
    g_assert_true(gtk_widget_get_visible(account.notice));
}

static void setup_case(void) {
    g_assert_null(account.client_id);
    CLICK(account.primary);
    g_assert_true(gtk_widget_get_visible(account.setup));
    GtkWidget *uri = gtk_widget_get_first_child(account.setup);
    g_assert_cmpstr(LABEL(uri), ==, BS_REDIRECT_URI);
    g_assert_true(gtk_label_get_selectable(GTK_LABEL(uri)));
    CLICK(gtk_widget_get_next_sibling(uri));
    WAIT_UNTIL(!pending);
    g_assert_cmpstr(last_uri, ==, "https://create.roblox.com/dashboard/credentials?activeTab=OAuthTab");
    gtk_editable_set_text(GTK_EDITABLE(account.client), "invalid");
    CLICK(account.primary);
    g_assert_true(gtk_widget_get_visible(account.notice));
    g_assert_null(account.client_id);
    g_assert_null(load_id());
    g_assert_cmpuint(launches, ==, 1);
    CLICK(account.secondary);
    g_assert_false(gtk_widget_get_visible(account.setup));
    CLICK(account.secondary);
    gtk_editable_set_text(GTK_EDITABLE(account.client), CLIENT);
    CLICK(account.primary);
    waiting();
    g_autofree char *saved = load_id();
    g_assert_cmpstr(saved, ==, CLIENT);
    account.listener->ready(NULL, "Roblox authorization was declined.", account.listener->data);
    check_out();
    g_assert_nonnull(strstr(LABEL(account.notice), "declined"));
    g_assert_cmpint(g_atomic_int_get(&received), ==, 0);
    close_menu();
    open_menu();
    g_assert_cmpstr(account.client_id, ==, CLIENT);
    CLICK(account.primary);
    waiting();
}

static void failure_case(void) {
    port_blocked = TRUE;
    CLICK(account.primary);
    check_out();
    g_assert_cmpuint(launches, ==, 0);
    g_assert_nonnull(strstr(LABEL(account.notice), "localhost:53682"));
    port_blocked = FALSE;
    browser_fails = TRUE;
    CLICK(account.primary);
    WAIT_UNTIL(!pending);
    check_out();
    g_assert_nonnull(strstr(LABEL(account.notice), "browser"));
    browser_fails = FALSE;
    CLICK(account.primary);
    waiting();
    expire();
    g_assert_nonnull(strstr(LABEL(account.notice), "timed out"));
    submit_code();
    resolve(FAILURE);
    check_out();
    g_assert_cmpstr(LABEL(account.notice), ==, "Profile unavailable.");
}

static void late_case(void) {
    // Cancel before the browser finishes opening, then retry immediately.
    browser_fails = TRUE;
    CLICK(account.primary);
    CLICK(account.primary);
    check_out();
    browser_fails = FALSE;
    submit_code();
    CLICK(account.primary);
    check_out();
    CLICK(account.primary);
    waiting();
    resolve(SUCCESS);
    waiting();
    CLICK(account.primary);
    check_out();
    submit_code();
    close_menu();
    open_menu();
    resolve(SUCCESS);
    check_out();
}

static void profile_case(void) {
    submit_code();
    resolve(SUCCESS);
    g_assert_nonnull(account.profile);
    g_assert_cmpstr(bs_account_user_id(), ==, "4321");
    g_assert_cmpstr(LABEL(account.badge), ==, "@MockPilot");
    g_assert_cmpstr(LABEL(account.heading), ==, "Mock Captain");
    g_assert_nonnull(strstr(LABEL(account.detail), "@MockPilot"));
    g_assert_nonnull(strstr(LABEL(account.detail), "4321"));
    g_assert_true(gtk_widget_has_css_class(account.button, "connected"));
    CLICK(account.primary);
    WAIT_UNTIL(!pending);
    g_assert_cmpstr(last_uri, ==, "https://www.roblox.com/users/4321/profile");
    CLICK(account.secondary);
    check_out();
    submit_code();
    resolve(SUCCESS);
    // Expiration must take effect even if the GTK timer has not run yet.
    g_assert_cmpstr(bs_account_user_id(), ==, "4321");
    account.profile->expires_at = g_get_monotonic_time();
    g_assert_null(bs_account_user_id());
    expire();
    g_assert_nonnull(strstr(LABEL(account.notice), "expired"));
    submit_code();
    resolve(SUCCESS);
    g_assert_nonnull(account.profile);
    g_assert_cmpstr(bs_account_user_id(), ==, "4321");
    close_menu();
    open_menu();
    g_assert_cmpstr(account.client_id, ==, CLIENT);
    check_out();
}

int main(int argc, char **argv) {
    g_assert_cmpint(argc, ==, 2);
    // Refuse to touch the user's configuration if launched without the harness.
    const char *home = g_getenv("BS_ACCOUNT_TEST_HOME");
    if (!home || !g_path_is_absolute(home) || g_strcmp0(home, g_getenv("HOME"))) return 2;
    g_autofree char *config = g_build_filename(home, "config", NULL);
    if (g_strcmp0(config, g_get_user_config_dir())) return 2;
    gtk_init();
    main_thread = g_thread_self();
    replies = g_async_queue_new();
    open_menu();
    if (!strcmp(argv[1], "setup")) setup_case();
    else if (!strcmp(argv[1], "errors")) failure_case();
    else if (!strcmp(argv[1], "late")) late_case();
    else if (!strcmp(argv[1], "profile")) profile_case();
    else g_assert_not_reached();
    close_menu();
    g_free(last_uri);
    g_async_queue_unref(replies);
    return 0;
}
