// SPDX-License-Identifier: GPL-3.0-only
// Existing Places only. https://create.roblox.com/docs/cloud/guides/usage-place-publishing
// One confirmed PATCH, then read-only operation checks. No retries or redirects.
#include <gtk/gtk.h>
#include <curl/curl.h>
#include <jansson.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "project_ui.h"

extern void bs_publish_status(const char *text);

#define ASSETS "https://apis.roblox.com/assets/v1/"
#define UNKNOWN "Résultat non confirmé. Vérifiez la Place sur Roblox avant tout nouvel envoi."
#define CANCELLED "Suivi interrompu. La version peut déjà exister. Vérifiez la Place sur Roblox."

typedef struct {
    GBytes *document;
    GCancellable *cancel;
    char *header;
    char place[20];
    bool live, binary;
} Upload;

typedef struct {
    char body[65536];
    size_t size;
    long status;
} Reply;

static void clear_secret(char *text) {
    if (!text) return;
    volatile char *p = text;
    while (*p) *p++ = 0;
}

static void upload_free(gpointer data) {
    Upload *job = data;
    clear_secret(job->header);
    g_free(job->header);
    g_bytes_unref(job->document);
    g_object_unref(job->cancel);
    g_free(job);
}

static bool valid_id(const char *value) {
    return value && *value >= '1' && *value <= '9' && strlen(value) <= 19 &&
           strspn(value, "0123456789") == strlen(value) &&
           (strlen(value) < 19 || strcmp(value, "9223372036854775807") <= 0);
}

static bool valid_key(const char *key) {
    if (!key || !*key || strlen(key) > 8192) return false;
    for (; *key; ++key)
        if (*key < 33 || *key > 126) return false;
    return true;
}

// The project dialogs apply the same rules.
bool bs_place_ok(const char *text) { return valid_id(text); }
bool bs_key_ok(const char *text) { return valid_key(text); }
void bs_forget(char *secret) { clear_secret(secret); }

static bool valid_operation(const char *path) {
    if (!path || !g_str_has_prefix(path, "operations/")) return false;
    const char *id = path + strlen("operations/");
    if (!*id || strlen(id) > 256) return false;
    for (; *id; ++id)
        if (!g_ascii_isalnum(*id) && *id != '-' && *id != '_') return false;
    return true;
}

static size_t receive(char *bytes, size_t size, size_t count, void *context) {
    Reply *reply = context;
    if (!size || count > (sizeof(reply->body) - reply->size) / size) return 0;
    memcpy(reply->body + reply->size, bytes, size * count);
    reply->size += size * count;
    return size * count;
}

static int interrupted(void *context, curl_off_t a, curl_off_t b, curl_off_t c, curl_off_t d) {
    (void)a; (void)b; (void)c; (void)d;
    return g_cancellable_is_cancelled(context);
}

static bool exchange(Upload *job, const char *url, const char *metadata, Reply *reply) {
    CURL *curl = curl_easy_init();
    if (!curl) return false;
    bool ok = false;
    curl_mime *form = NULL;
    struct curl_slist *headers = curl_slist_append(NULL, job->header);
    if (!headers) goto cleanup;
#define OPTION(k, v) do { if (curl_easy_setopt(curl, CURLOPT_##k, v) != CURLE_OK) goto cleanup; } while (0)
    OPTION(URL, url);
    OPTION(PROTOCOLS_STR, "https");
    OPTION(FOLLOWLOCATION, 0L);
    OPTION(PROXY, "");
    OPTION(SSL_VERIFYHOST, 2L);
    OPTION(SSL_VERIFYPEER, 1L);
    OPTION(NOSIGNAL, 1L);
    OPTION(CONNECTTIMEOUT, 8L);
    OPTION(TIMEOUT, metadata ? 45L : 10L);
    OPTION(HTTPHEADER, headers);
    OPTION(WRITEFUNCTION, receive);
    OPTION(WRITEDATA, reply);
    OPTION(NOPROGRESS, 0L);
    OPTION(XFERINFOFUNCTION, interrupted);
    OPTION(XFERINFODATA, job->cancel);
    if (metadata) {
        size_t length;
        const char *bytes = g_bytes_get_data(job->document, &length);
        form = curl_mime_init(curl);
        if (!form) goto cleanup;
        curl_mimepart *params = curl_mime_addpart(form);
        curl_mimepart *file = curl_mime_addpart(form);
        if (!params || !file ||
            curl_mime_name(params, "request") ||
            curl_mime_data(params, metadata, CURL_ZERO_TERMINATED) ||
            curl_mime_name(file, "fileContent") ||
            curl_mime_filename(file, job->binary ? "Place.rbxl" : "Place.rbxlx") ||
            curl_mime_type(file, job->binary ? "application/octet-stream" : "application/xml") ||
            curl_mime_data(file, bytes, length)) goto cleanup;
        OPTION(MIMEPOST, form);
        OPTION(CUSTOMREQUEST, "PATCH");
    }
#undef OPTION
    if (!g_cancellable_is_cancelled(job->cancel) && curl_easy_perform(curl) == CURLE_OK)
        ok = curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &reply->status) == CURLE_OK;
cleanup:
    curl_easy_cleanup(curl);
    curl_mime_free(form);
    if (headers) clear_secret(headers->data);
    curl_slist_free_all(headers);
    return ok;
}

typedef bool (*Transport)(Upload *, const char *, const char *, Reply *);

static char *submit(Upload *job, Transport transport, unsigned delay_ms) {
    if (!valid_id(job->place)) return g_strdup("Place ID invalide.");
    g_autofree char *asset = g_strdup_printf("assets/%s", job->place);
    g_autofree char *metadata = g_strdup_printf(
        "{\"assetId\":%s,\"assetType\":\"Place\",\"published\":%s}",
        job->place, job->live ? "true" : "false");
    g_autofree char *operation = NULL;
    for (unsigned attempt = 0; attempt <= 15; ++attempt) {
        if (attempt)
            for (unsigned ms = 0; ms < delay_ms; ms += 100) {
                if (g_cancellable_is_cancelled(job->cancel)) return g_strdup(CANCELLED);
                g_usleep(100000);
            }
        if (g_cancellable_is_cancelled(job->cancel)) return g_strdup(CANCELLED);
        g_autofree char *url = g_strconcat(ASSETS, operation ? operation : asset, NULL);
        Reply reply = {0};
        bool ok = transport(job, url, attempt ? NULL : metadata, &reply);
        if (g_cancellable_is_cancelled(job->cancel)) return g_strdup(CANCELLED);
        if (!ok) return g_strdup(UNKNOWN);
        if (reply.status < 200 || reply.status >= 300) {
            if (attempt) return g_strdup(UNKNOWN);
            if (reply.status == 401 || reply.status == 403)
                return g_strdup("Accès refusé. Vérifiez la clé et sa permission pour cette expérience.");
            if (reply.status == 429) return g_strdup("Limite Roblox atteinte. Vérifiez la Place avant de réessayer.");
            if (reply.status == 400 || reply.status == 404)
                return g_strdup("Envoi refusé. Vérifiez la Place et le fichier envoyé.");
            return g_strdup(UNKNOWN);
        }
        json_auto_t *result = json_loadb(reply.body, reply.size, JSON_REJECT_DUPLICATES, NULL);
        const char *path = json_string_value(json_object_get(result, "path"));
        if (!valid_operation(path) || (operation && strcmp(operation, path))) return g_strdup(UNKNOWN);
        if (!operation) operation = g_strdup(path);
        if (json_object_get(result, "error")) return g_strdup("Roblox a signalé un échec. Vérifiez la Place.");
        json_t *done = json_object_get(result, "done");
        json_t *response = json_object_get(result, "response");
        if ((!done || json_is_false(done)) && !response) continue;
        const char *target = json_string_value(json_object_get(response, "path"));
        const char *revision = json_string_value(json_object_get(response, "revisionId"));
        json_t *published = json_object_get(response, "isPublished");
        if (!json_is_true(done) || !target || strcmp(target, asset) || !valid_id(revision) ||
            !json_is_boolean(published) || json_is_true(published) != job->live) return g_strdup(UNKNOWN);
        return g_strdup_printf("Place %s · Version %s %s.", job->place, revision,
                               job->live ? "publiée" : "enregistrée en brouillon");
    }
    return g_strdup(UNKNOWN);
}

typedef struct {
    GtkWindow *dialog;
    GtkWidget *place, *key, *live, *verify, *warning, *next, *cancel, *fields, *review;
    Upload *job;
    GCancellable *cancel_io;
    bool confirming, running;
} Form;

static GtkWindow *pending;

static void destroy_form(gpointer data) {
    Form *form = data;
    g_cancellable_cancel(form->cancel_io);
    g_object_unref(form->cancel_io);
    if (form->job) upload_free(form->job);
    g_free(form);
}

static void worker(GTask *task, gpointer source, gpointer data, GCancellable *cancel) {
    (void)source; (void)cancel;
    char *result = submit(data, exchange, 2000);
    g_task_return_pointer(task, result, g_free);
}

static void finished(GObject *source, GAsyncResult *result, gpointer data) {
    (void)source;
    GWeakRef *ref = data;
    g_autoptr(GtkWindow) dialog = g_weak_ref_get(ref);
    g_weak_ref_clear(ref);
    g_free(ref);
    g_autofree char *status = g_task_propagate_pointer(G_TASK(result), NULL);
    if (!dialog || !gtk_widget_get_mapped(GTK_WIDGET(dialog))) return;
    gtk_window_destroy(dialog);
    bs_publish_status(status ? status : CANCELLED);
}

static gboolean abort_upload(GtkWindow *window, gpointer data) {
    Form *form = data;
    if (!form->running) {
        gtk_editable_set_text(GTK_EDITABLE(form->key), "");
        gtk_window_destroy(window);
    } else {
        g_cancellable_cancel(form->cancel_io);
        gtk_widget_set_sensitive(form->cancel, FALSE);
        gtk_label_set_text(GTK_LABEL(form->warning), CANCELLED);
    }
    return TRUE;
}

static void cancel_clicked(GtkButton *button, gpointer data) {
    (void)button;
    Form *form = data;
    abort_upload(form->dialog, form);
}

static void advance(GtkButton *button, gpointer data) {
    (void)button;
    Form *form = data;
    if (form->running) return;
    Upload *job = form->job;
    if (!form->confirming) {
        const char *place = gtk_editable_get_text(GTK_EDITABLE(form->place));
        const char *key = gtk_editable_get_text(GTK_EDITABLE(form->key));
        if (!valid_id(place) || !valid_key(key)) {
            gtk_label_set_text(GTK_LABEL(form->warning), "Indiquez un Place ID numérique et une clé sans espaces.");
            return;
        }
        g_strlcpy(job->place, place, sizeof(job->place));
        job->live = gtk_check_button_get_active(GTK_CHECK_BUTTON(form->live));
        job->header = g_strconcat("x-api-key: ", key, NULL);
        gtk_editable_set_text(GTK_EDITABLE(form->key), "");
        form->confirming = true;
        gtk_widget_set_visible(form->fields, FALSE);
        gtk_widget_set_visible(form->review, TRUE);
        g_autofree char *text = g_strdup_printf(
            "Place %s · %zu octets\n\n%s\n\n%s "
            "Les objets absents seront perdus dans la nouvelle version. Conservez une sauvegarde et vérifiez la destination.\n\n"
            "Ressaisissez le Place ID pour confirmer.", job->place, g_bytes_get_size(job->document),
            job->live ? "Cette publication affectera les joueurs." : "Ce brouillon Roblox restera non publié.",
            job->binary ? "Toute la Place sera remplacée par le fichier RBXL, scripts non vérifiés inclus."
                        : "Toute la Place sera remplacée par cette scène et son script.");
        gtk_label_set_text(GTK_LABEL(form->warning), text);
        gtk_button_set_label(GTK_BUTTON(form->next), job->live ? "Publier sur Roblox" : "Envoyer le brouillon");
        if (job->live) gtk_widget_add_css_class(form->next, "destructive-action");
        gtk_widget_grab_focus(form->verify);
        return;
    }
    if (strcmp(gtk_editable_get_text(GTK_EDITABLE(form->verify)), job->place)) {
        gtk_widget_grab_focus(form->verify);
        gtk_widget_add_css_class(form->verify, "error");
        return;
    }
    static bool curl_ready;
    if (!curl_ready) curl_ready = curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;
    if (!curl_ready) {
        gtk_label_set_text(GTK_LABEL(form->warning), "Connexion indisponible. Aucun envoi.");
        gtk_widget_set_sensitive(form->next, FALSE);
        return;
    }
    form->running = true;
    gtk_widget_set_visible(form->review, FALSE);
    gtk_widget_set_visible(form->next, FALSE);
    gtk_label_set_text(GTK_LABEL(form->warning), "Envoi et vérification chez Roblox…\nInterrompre ne peut pas annuler un envoi déjà reçu.");
    gtk_button_set_label(GTK_BUTTON(form->cancel), "Interrompre le suivi");
    GWeakRef *ref = g_new0(GWeakRef, 1);
    g_weak_ref_init(ref, form->dialog);
    g_autoptr(GTask) task = g_task_new(NULL, NULL, finished, ref);
    form->job = NULL; // The task now owns the upload.
    g_task_set_task_data(task, job, upload_free);
    g_task_run_in_thread(task, worker);
}

static void field(GtkWidget *parent, const char *caption, GtkWidget *input) {
    GtkWidget *label = gtk_label_new(caption);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_box_append(GTK_BOX(parent), label);
    gtk_box_append(GTK_BOX(parent), input);
}

static void publish_dialog(GtkWindow *win, const uint8_t *bytes, size_t len, const char *binary_name) {
    if (pending) {
        gtk_window_present(pending);
        return;
    }
    Form *form = g_new0(Form, 1);
    form->job = g_new0(Upload, 1);
    form->job->document = g_bytes_new(bytes, len);
    form->job->binary = binary_name != NULL;
    form->job->cancel = g_cancellable_new();
    form->cancel_io = g_object_ref(form->job->cancel);
    form->dialog = pending = GTK_WINDOW(gtk_window_new());
    g_object_add_weak_pointer(G_OBJECT(pending), (gpointer *)&pending);
    g_object_set_data_full(G_OBJECT(pending), "publish", form, destroy_form);
    gtk_window_set_title(pending, "Roblox Open Cloud");
    gtk_window_set_transient_for(pending, win);
    gtk_window_set_destroy_with_parent(pending, TRUE);
    gtk_window_set_modal(pending, TRUE);
    gtk_window_set_default_size(pending, 440, -1);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_set_margin_top(root, 20);
    gtk_widget_set_margin_bottom(root, 20);
    gtk_widget_set_margin_start(root, 20);
    gtk_widget_set_margin_end(root, 20);
    gtk_window_set_child(pending, root);
    form->fields = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    const char *title = binary_name ? binary_name : win ? gtk_window_get_title(win) : NULL;
    if (title && *title) {
        g_autofree char *caption = g_strdup_printf("%s\n%s",
            binary_name ? "Fichier RBXL entier, scripts non vérifiés inclus" : "Scène éditable envoyée en entier",
            title);
        GtkWidget *source = gtk_label_new(caption);
        gtk_label_set_wrap(GTK_LABEL(source), TRUE);
        gtk_label_set_wrap_mode(GTK_LABEL(source), PANGO_WRAP_WORD_CHAR);
        gtk_label_set_max_width_chars(GTK_LABEL(source), 52);
        gtk_label_set_xalign(GTK_LABEL(source), 0);
        // Remain visible while the destination is confirmed.
        gtk_box_append(GTK_BOX(root), source);
    }
    gtk_box_append(GTK_BOX(root), form->fields);
    form->place = gtk_entry_new();
    gtk_entry_set_input_purpose(GTK_ENTRY(form->place), GTK_INPUT_PURPOSE_DIGITS);
    field(form->fields, "Place ID de la destination existante", form->place);
    form->key = gtk_password_entry_new();
    gtk_editable_set_enable_undo(GTK_EDITABLE(form->key), FALSE);
    field(form->fields, "Clé Open Cloud · utilisée pour cet envoi uniquement", form->key);
    form->live = gtk_check_button_new_with_label("Publier pour les joueurs au lieu du brouillon");
    gtk_box_append(GTK_BOX(form->fields), form->live);
    form->warning = gtk_label_new("Par défaut, une nouvelle version non publiée sera envoyée. "
                                  "Utilisez une clé limitée à cette expérience. Préférez une Place de test.");
    gtk_label_set_wrap(GTK_LABEL(form->warning), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(form->warning), 52);
    gtk_label_set_xalign(GTK_LABEL(form->warning), 0);
    gtk_box_append(GTK_BOX(root), form->warning);
    form->review = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    form->verify = gtk_entry_new();
    gtk_entry_set_input_purpose(GTK_ENTRY(form->verify), GTK_INPUT_PURPOSE_DIGITS);
    field(form->review, "Confirmer le Place ID", form->verify);
    gtk_box_append(GTK_BOX(root), form->review);
    gtk_widget_set_visible(form->review, FALSE);
    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(actions, GTK_ALIGN_END);
    gtk_box_append(GTK_BOX(root), actions);
    form->cancel = gtk_button_new_with_label("Annuler");
    form->next = gtk_button_new_with_label("Vérifier la destination");
    gtk_box_append(GTK_BOX(actions), form->cancel);
    gtk_box_append(GTK_BOX(actions), form->next);
    g_signal_connect(pending, "close-request", G_CALLBACK(abort_upload), form);
    g_signal_connect(form->cancel, "clicked", G_CALLBACK(cancel_clicked), form);
    g_signal_connect(form->next, "clicked", G_CALLBACK(advance), form);
    gtk_window_present(pending);
}

void bs_publish(GtkWindow *win, const uint8_t *xml, size_t len) {
    if (!xml || !len || len > 8 * 1024 * 1024 || memchr(xml, 0, len)) {
        bs_publish_status("Document RBXLX invalide ou trop grand.");
        return;
    }
    publish_dialog(win, xml, len, NULL);
}

// RBXM and RBXL share a binary header. The caller must first validate the
// complete hierarchy and require a Workspace. Never read a path supplied here.
static bool binary_source(const uint8_t *bytes, size_t len, const char *filename) {
    static const uint8_t header[] = "<roblox!\x89\xff\r\n\x1a\n\x00\x00";
    if (!bytes || len < 48 || len > 8 * 1024 * 1024 ||
        memcmp(bytes, header, sizeof(header) - 1) != 0 ||
        !filename || !g_str_has_suffix(filename, ".rbxl") || !g_utf8_validate(filename, -1, NULL))
        return false;
    for (const char *p = filename; *p; p = g_utf8_next_char(p)) {
        gunichar c = g_utf8_get_char(p);
        if (!g_unichar_isprint(c) || g_unichar_type(c) == G_UNICODE_FORMAT ||
            c == 0x2028 || c == 0x2029) return false;
    }
    return true;
}

void bs_publish_place(GtkWindow *win, const uint8_t *bytes, size_t len, const char *filename) {
    if (!binary_source(bytes, len, filename)) {
        bs_publish_status("Envoi refusé. Sélectionnez une Place .rbxl valide de 8 Mio maximum.");
        return;
    }
    g_autofree char *name = g_path_get_basename(filename);
    publish_dialog(win, bytes, len, name);
}
