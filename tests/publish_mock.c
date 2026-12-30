// SPDX-License-Identifier: GPL-3.0-only
// Compile with --wrap=curl_easy_perform. The test binary has no live transport.
#include "../studio/native/publish.c"

static unsigned requests;
static bool live;
static const char *initial, *final;
static long http;
static unsigned cancel_at;

static bool allow_mock, completed;
static gint simulated_requests;
static bool binary, file_seen, type_seen, payload_seen;
static const uint8_t sample[64] = "<roblox!\x89\xff\r\n\x1a\n\x00\x00\x01\x00\x01\x02";
static const uint8_t xml[] = "<roblox/>";

CURLcode __real_curl_mime_filename(curl_mimepart *part, const char *name);
CURLcode __real_curl_mime_type(curl_mimepart *part, const char *type);
CURLcode __real_curl_mime_data(curl_mimepart *part, const char *bytes, size_t size);

CURLcode __wrap_curl_mime_filename(curl_mimepart *part, const char *name) {
    g_assert_cmpstr(name, ==, binary ? "Place.rbxl" : "Place.rbxlx");
    file_seen = true;
    return __real_curl_mime_filename(part, name);
}
CURLcode __wrap_curl_mime_type(curl_mimepart *part, const char *type) {
    g_assert_cmpstr(type, ==, binary ? "application/octet-stream" : "application/xml");
    type_seen = true;
    return __real_curl_mime_type(part, type);
}
CURLcode __wrap_curl_mime_data(curl_mimepart *part, const char *bytes, size_t size) {
    if (size == CURL_ZERO_TERMINATED) {
        g_assert_cmpstr(bytes, ==, live ?
            "{\"assetId\":1234,\"assetType\":\"Place\",\"published\":true}" :
            "{\"assetId\":1234,\"assetType\":\"Place\",\"published\":false}");
    } else {
        const uint8_t *expected = binary ? sample : xml;
        size_t length = binary ? sizeof(sample) : sizeof(xml) - 1;
        g_assert_cmpmem(bytes, size, expected, length);
        payload_seen = true;
    }
    return __real_curl_mime_data(part, bytes, size);
}

CURLcode __wrap_curl_easy_perform(CURL *handle) {
    g_assert_true(allow_mock && file_seen && type_seen && payload_seen);
    char *url = NULL;
    g_assert_cmpint(curl_easy_getinfo(handle, CURLINFO_EFFECTIVE_URL, &url), ==, CURLE_OK);
    g_assert_cmpstr(url, ==, ASSETS "assets/1234");
    g_atomic_int_inc(&simulated_requests);
    return CURLE_OPERATION_TIMEDOUT;
}

void bs_publish_status(const char *text) {
    g_assert_cmpstr(text, ==, UNKNOWN);
    completed = true;
}

static bool mock(Upload *job, const char *url, const char *metadata, Reply *out) {
    ++requests;
    g_assert_cmpstr(job->header, ==, "x-api-key: mock");
    if (requests == 1) {
        g_assert_cmpstr(url, ==, ASSETS "assets/1234");
        g_assert_cmpstr(metadata, ==, live ?
            "{\"assetId\":1234,\"assetType\":\"Place\",\"published\":true}" :
            "{\"assetId\":1234,\"assetType\":\"Place\",\"published\":false}");
    } else {
        g_assert_null(metadata);
        g_assert_cmpstr(url, ==, ASSETS "operations/Op_123-a");
    }
    const char *reply = requests == 1 ? initial : final;
    out->status = http;
    if (requests == cancel_at) g_cancellable_cancel(job->cancel);
    if (!reply) return false;
    size_t n = strlen(reply);
    return receive((char *)reply, 1, n, out) == n;
}

static void check(const char *expected, unsigned count) {
    requests = 0;
    Upload job = {.cancel = g_cancellable_new(), .header = "x-api-key: mock",
                  .place = "1234", .live = live};
    g_autofree char *message = submit(&job, mock, 0);
    g_assert_cmpuint(requests, ==, count);
    g_assert_nonnull(strstr(message, expected));
    g_assert_null(strstr(message, "mock"));
    g_object_unref(job.cancel);
}

#define PATH "\"path\":\"operations/Op_123-a\""
#define TARGET "\"path\":\"assets/1234\""
#define SUCCESS "{" PATH ",\"done\":true,\"response\":{"
#define VERSION TARGET ",\"revisionId\":\"75\",\"isPublished\":"

static void protocol(void) {
    http = 200;
    initial = "{" PATH "}";
    final = SUCCESS VERSION "false}}";
    check("Version 75 enregistrée en brouillon", 2);
    live = true;
    check(UNKNOWN, 2);
    final = SUCCESS VERSION "true}}";
    check("Version 75 publiée", 2);
    cancel_at = 1;
    check(CANCELLED, 1);
    cancel_at = 0;
    http = 403;
    check("Accès refusé", 1);
    http = 429;
    check("Limite", 1);
    http = 302;
    check(UNKNOWN, 1);
    http = 200;
    final = "{" PATH ",\"done\":false}";
    check(UNKNOWN, 16);
    final = "{" PATH ",\"done\":true,\"error\":{\"message\":\"mock\"}}";
    check("échec", 2);
    final = SUCCESS VERSION "true,\"isPublished\":false}}";
    check(UNKNOWN, 2);
    final = SUCCESS VERSION "true}} trailing";
    check(UNKNOWN, 2);
    final = SUCCESS "\"path\":\"assets/4321\",\"revisionId\":\"75\",\"isPublished\":true}}";
    check(UNKNOWN, 2);
    final = SUCCESS TARGET ",\"revisionId\":\"75e-2\",\"isPublished\":true}}";
    check(UNKNOWN, 2);
    final = SUCCESS VERSION "1}}";
    check(UNKNOWN, 2);
    final = "{\"path\":\"operations/different\",\"done\":true,\"response\":{" VERSION "true}}";
    check(UNKNOWN, 2);
    final = NULL;
    check(UNKNOWN, 2);
    initial = "{\"path\":\"operations/../other\"}";
    check(UNKNOWN, 1);
    initial = NULL;
    check(UNKNOWN, 1);
}

static void validation(void) {
    g_assert_true(valid_id("9223372036854775807"));
    g_assert_false(valid_id("9223372036854775808"));
    g_assert_false(valid_id("1\n2"));
    g_assert_false(valid_id("0"));
    g_assert_false(valid_id("001"));
    g_assert_false(valid_key("mock\r\nX-Fake: 1"));
    g_assert_false(valid_key(""));
    g_assert_false(valid_operation("operations/"));
    g_assert_false(valid_operation("https://example.invalid/operations/1"));
    g_assert_false(valid_operation("operations/1?a=b"));
    Reply reply = {.size = 65535};
    char byte = 0;
    g_assert_cmpuint(receive(&byte, 1, 2, &reply), ==, 0);
    g_assert_cmpuint(receive(&byte, 1, 1, &reply), ==, 1);
    g_assert_cmpuint(receive(&byte, 1, 1, &reply), ==, 0);
}

static void binary_inputs(void) {
    g_assert_true(binary_source(sample, sizeof(sample), "Épreuve.rbxl"));
    g_assert_false(binary_source(sample, sizeof(sample), "Faux.rbxm"));
    g_assert_false(binary_source(sample, sizeof(sample), "Faux.rbxlx"));
    g_assert_false(binary_source(sample, sizeof(sample), "Faux.rbxl.txt"));
    g_assert_false(binary_source(sample, sizeof(sample), "Faux\n.rbxl"));
    g_assert_false(binary_source(sample, sizeof(sample), "Faux\xe2\x80\xae.rbxl"));
    g_assert_false(binary_source(sample, sizeof(sample), NULL));
    g_assert_false(binary_source(sample, sizeof(sample), "test/\xff.rbxl"));
    g_assert_false(binary_source(sample, sizeof(sample) - 32, "Faux.rbxl"));
    g_assert_false(binary_source(sample, 8388609, "Faux.rbxl"));
    g_assert_false(binary_source(NULL, sizeof(sample), "Faux.rbxl"));
    for (size_t i = 0; i < 16; ++i) {
        uint8_t damaged[sizeof(sample)];
        memcpy(damaged, sample, sizeof(sample));
        damaged[i] ^= 1;
        g_assert_false(binary_source(damaged, sizeof(damaged), "Faux.rbxl"));
    }
}

static Form *review(GtkWindow *win) {
    if (binary) {
        uint8_t temporary[sizeof(sample)];
        memcpy(temporary, sample, sizeof(sample));
        bs_publish_place(win, temporary, sizeof(temporary), "hidden-folder/Îles.rbxl");
        memset(temporary, 0, sizeof(temporary));
    } else {
        bs_publish(win, xml, sizeof(xml) - 1);
    }
    Form *form = g_object_get_data(G_OBJECT(pending), "publish");
    g_assert_cmpint(form->job->binary, ==, binary);
    GtkWidget *source = gtk_widget_get_first_child(gtk_window_get_child(pending));
    const char *caption = gtk_label_get_text(GTK_LABEL(source));
    g_assert_nonnull(strstr(caption, binary ? "Îles.rbxl" : "Active.rbxlx"));
    g_assert_null(strstr(caption, "hidden-folder"));
    if (binary) g_assert_nonnull(strstr(caption, "scripts non vérifiés"));
    g_assert_false(gtk_check_button_get_active(GTK_CHECK_BUTTON(form->live)));
    g_assert_true(GTK_IS_PASSWORD_ENTRY(form->key));
    gtk_check_button_set_active(GTK_CHECK_BUTTON(form->live), live);
    gtk_editable_set_text(GTK_EDITABLE(form->place), "1234");
    gtk_editable_set_text(GTK_EDITABLE(form->key), "mock");
    g_signal_emit_by_name(form->next, "clicked");
    g_assert_true(form->confirming);
    g_assert_false(form->running);
    g_assert_true(gtk_widget_get_visible(source));
    g_assert_cmpstr(gtk_editable_get_text(GTK_EDITABLE(form->key)), ==, "");
    const char *warning = gtk_label_get_text(GTK_LABEL(form->warning));
    g_assert_nonnull(strstr(warning, "1234"));
    g_assert_nonnull(strstr(warning, "Toute la Place sera remplacée"));
    if (binary) g_assert_nonnull(strstr(warning, "scripts non vérifiés"));
    return form;
}

static void dialogs(void) {
    gtk_init();
    GtkWindow *win = GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(win, "Active.rbxlx");
    gtk_window_present(win);
    for (int i = 0; i < 4; ++i) {
        binary = i >= 2;
        live = i % 2;
        allow_mock = false;
        Form *form = review(win);
        gtk_editable_set_text(GTK_EDITABLE(form->verify), "4321");
        g_signal_emit_by_name(form->next, "clicked");
        g_assert_false(form->running);
        g_signal_emit_by_name(form->cancel, "clicked");
        while (g_main_context_iteration(NULL, FALSE)) {}
        g_assert_null(pending);

        // Only a second click with the correct target may reach the wrapped
        // transport. A timeout or double-click must not repeat the upload.
        form = review(win);
        completed = file_seen = type_seen = payload_seen = false;
        allow_mock = true;
        gtk_editable_set_text(GTK_EDITABLE(form->verify), "1234");
        g_signal_emit_by_name(form->next, "clicked");
        g_signal_emit_by_name(form->next, "clicked");
        while (!completed) g_main_context_iteration(NULL, TRUE);
        g_assert_cmpint(g_atomic_int_get(&simulated_requests), ==, i + 1);
    }
    gtk_window_destroy(win);
}

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    if (!strcmp(argv[1], "validation")) validation();
    else if (!strcmp(argv[1], "protocol")) protocol();
    else if (!strcmp(argv[1], "binary")) binary_inputs();
    else if (!strcmp(argv[1], "dialogs")) dialogs();
    else return 1;
    return 0;
}
