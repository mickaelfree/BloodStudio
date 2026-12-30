// SPDX-License-Identifier: GPL-3.0-only
// Native sign-in from GTK to the real loopback socket and back. Only the
// browser and the two external HTTP transfers are intercepted by the linker.
#include "../studio/native/account.c"
#include <curl/curl.h>
#include <stdarg.h>

#define CLIENT "1234567890"
#define API "https://apis.roblox.com/oauth/v1/"
#define GET(table, key) ((const char *)g_hash_table_lookup(table, key))
#define CLICK(w) g_signal_emit_by_name(w, "clicked")

static GSocket *browser;
static char *challenge;
static unsigned calls;
static struct {
    const char *url, *form;
    struct curl_slist *headers;
    curl_write_callback write;
    void *output;
} request;

void __wrap_gtk_uri_launcher_launch(GtkUriLauncher *launcher, GtkWindow *owner, GCancellable *cancel,
                                    GAsyncReadyCallback callback, gpointer data) {
    g_assert_true(owner == account.owner && cancel == account.attempt);
    g_assert_null(browser);
    const char *url = gtk_uri_launcher_get_uri(launcher);
    g_assert_true(g_str_has_prefix(url, API "authorize?"));
    g_autoptr(GHashTable) params = g_uri_parse_params(strchr(url, '?') + 1, -1, "&", 0, NULL);
    g_assert_cmpstr(GET(params, "client_id"), ==, CLIENT);
    g_assert_cmpstr(GET(params, "redirect_uri"), ==, "http://localhost:53682/oauth/callback");
    g_assert_cmpstr(GET(params, "code_challenge_method"), ==, "S256");
    challenge = g_strdup(GET(params, "code_challenge"));
    g_assert_cmpuint(strlen(challenge), ==, 43);
    const char *state = GET(params, "state");
    g_assert_cmpuint(strlen(state), ==, 43);
    // Never use a proxy, resolve a hostname or follow a URI from the application.
    g_autoptr(GInetAddress) ip = g_inet_address_new_loopback(G_SOCKET_FAMILY_IPV4);
    g_autoptr(GSocketAddress) addr = g_inet_socket_address_new(ip, 53682);
    browser = g_socket_new(G_SOCKET_FAMILY_IPV4, G_SOCKET_TYPE_STREAM, G_SOCKET_PROTOCOL_TCP, NULL);
    g_socket_set_timeout(browser, 2);
    g_assert_true(g_socket_connect(browser, addr, NULL, NULL));
    g_autofree char *get = g_strdup_printf("GET /oauth/callback?code=mock%%2Bauth&state=%s HTTP/1.1\r\n"
                                           "Host: localhost:53682\r\nConnection: close\r\n\r\n", state);
    g_assert_cmpint(g_socket_send(browser, get, strlen(get), NULL, NULL), ==, (gssize)strlen(get));
    g_autoptr(GTask) task = g_task_new(launcher, cancel, callback, data);
    g_task_return_boolean(task, TRUE);
}

gboolean __wrap_gtk_uri_launcher_launch_finish(GtkUriLauncher *launcher, GAsyncResult *result, GError **error) {
    g_assert_true(g_task_is_valid(result, launcher));
    return g_task_propagate_boolean(G_TASK(result), error);
}

CURLcode __wrap_curl_easy_setopt(CURL *curl, CURLoption option, ...) {
    g_assert_nonnull(curl);
    va_list ap;
    va_start(ap, option);
    switch (option) {
    case CURLOPT_URL: request.url = va_arg(ap, const char *); break;
    case CURLOPT_POSTFIELDS: request.form = va_arg(ap, const char *); break;
    case CURLOPT_HTTPHEADER: request.headers = va_arg(ap, struct curl_slist *); break;
    case CURLOPT_WRITEFUNCTION: request.write = va_arg(ap, curl_write_callback); break;
    case CURLOPT_WRITEDATA: request.output = va_arg(ap, void *); break;
    default: break;
    }
    va_end(ap);
    return CURLE_OK;
}

CURLcode __wrap_curl_easy_getinfo(CURL *curl, CURLINFO what, ...) {
    g_assert_nonnull(curl);
    va_list ap;
    va_start(ap, what);
    if (what == CURLINFO_RESPONSE_CODE) *va_arg(ap, long *) = 200;
    else if (what == CURLINFO_CONTENT_TYPE) *va_arg(ap, char **) = "application/json";
    else g_assert_not_reached();
    va_end(ap);
    return CURLE_OK;
}

static void check_token_form(void) {
    g_autoptr(GHashTable) params = g_uri_parse_params(request.form, -1, "&", G_URI_PARAMS_WWW_FORM, NULL);
    g_assert_cmpstr(GET(params, "client_id"), ==, CLIENT);
    g_assert_cmpstr(GET(params, "code"), ==, "mock+auth");
    g_assert_cmpstr(GET(params, "redirect_uri"), ==, "http://localhost:53682/oauth/callback");
    const char *verifier = GET(params, "code_verifier");
    g_assert_cmpuint(strlen(verifier), ==, 43);
    g_autoptr(GChecksum) sha = g_checksum_new(G_CHECKSUM_SHA256);
    g_checksum_update(sha, (const guchar *)verifier, strlen(verifier));
    guint8 digest[32];
    gsize length = sizeof digest;
    g_checksum_get_digest(sha, digest, &length);
    g_autofree char *encoded = g_base64_encode(digest, length);
    g_strdelimit(encoded, "+", '-');
    g_strdelimit(encoded, "/", '_');
    encoded[strcspn(encoded, "=")] = '\0';
    g_assert_true(!strcmp(challenge, encoded));
}

CURLcode __wrap_curl_easy_perform(CURL *curl) {
    g_assert_nonnull(curl);
    g_assert_cmpuint(calls, <, 2);
    char *body;
    if (calls++ == 0) {
        g_assert_cmpstr(request.url, ==, API "token");
        check_token_form();
        body = "{\"access_token\":\"mock-bearer\",\"token_type\":\"Bearer\",\"expires_in\":180}";
    } else {
        g_assert_cmpstr(request.url, ==, API "userinfo");
        g_assert_cmpstr(request.headers->data, ==, "Authorization: Bearer mock-bearer");
        body = "{\"sub\":\"42\",\"preferred_username\":\"Pilot42\",\"name\":\"Test Pilot\"}";
    }
    g_assert_cmpuint(request.write(body, 1, strlen(body), request.output), ==, strlen(body));
    memset(&request, 0, sizeof request);
    return CURLE_OK;
}

int main(void) {
    const char *home = g_getenv("BS_ACCOUNT_TEST_HOME");
    if (!home || !g_path_is_absolute(home) || g_strcmp0(home, g_getenv("HOME"))) return 2;
    g_autofree char *config = g_build_filename(home, "config", NULL);
    if (g_strcmp0(config, g_get_user_config_dir())) return 2;
    gtk_init();
    GtkWindow *window = GTK_WINDOW(gtk_window_new());
    gtk_window_set_default_size(window, 720, 600);
    gtk_window_set_child(window, bs_account_button(window, gtk_image_new()));
    gtk_window_present(window);
    while (!gtk_widget_get_mapped(account.button)) g_main_context_iteration(NULL, TRUE);
    bs_open_account();
    while (!bs_account_visible()) g_main_context_iteration(NULL, TRUE);
    g_assert_null(account.client_id);
    CLICK(account.primary);
    gtk_editable_set_text(GTK_EDITABLE(account.client), CLIENT);
    CLICK(account.primary);
    g_assert_nonnull(browser);
    while (account.attempt) g_main_context_iteration(NULL, TRUE);
    g_assert_nonnull(account.profile);
    g_assert_cmpuint(calls, ==, 2);
    char status[64] = {0};
    g_assert_cmpint(g_socket_receive(browser, status, sizeof status - 1, NULL, NULL), >, 0);
    g_assert_true(g_str_has_prefix(status, "HTTP/1.1 200 "));
    g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(account.badge)), ==, "@Pilot42");
    g_assert_cmpstr(gtk_button_get_label(GTK_BUTTON(account.secondary)), ==, "Sign out");
    CLICK(account.secondary);
    g_assert_null(account.profile);
    g_assert_null(account.listener);
    g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(account.badge)), ==, "Sign in");
    bs_account_close();
    gtk_window_destroy(window);
    g_object_unref(browser);
    g_free(challenge);
    return 0;
}
