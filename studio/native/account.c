// SPDX-License-Identifier: GPL-3.0-only
// One native editor window. GTK and the short-lived loopback listener share
// its main context. Only the HTTPS exchange runs on a worker thread.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "account.h"
#include "account_callback.h"
#include "account_request.h"
#include "account_transport.h"
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DASHBOARD "https://create.roblox.com/dashboard/credentials?activeTab=OAuthTab"

static struct {
    GtkWindow *owner;
    GtkWidget *button, *popup, *badge, *heading, *detail, *primary, *secondary;
    GtkWidget *setup, *client, *notice;
    char *client_id;
    BsRequest *request;
    BsCallback *listener;
    GCancellable *attempt;
    BsProfile *profile;
    guint timer;
} account;

static char *config_path(void) {
    return g_build_filename(g_get_user_config_dir(), "BloodStudio", "roblox-client-id", NULL);
}

static char *load_id(void) {
    g_autofree char *path = config_path();
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return NULL;
    struct stat status;
    char id[65];
    ssize_t n = -1;
    if (!fstat(fd, &status) && S_ISREG(status.st_mode) && status.st_size <= 64)
        n = read(fd, id, sizeof id);
    close(fd);
    if (n < 1 || n > 64 || n != status.st_size || memchr(id, 0, n)) return NULL;
    id[n] = 0;
    return bs_client_id_valid(id) ? g_strdup(id) : NULL;
}

static gboolean save_id(const char *id) {
    g_autofree char *path = config_path();
    g_autofree char *dir = g_path_get_dirname(path);
    return bs_client_id_valid(id) && g_mkdir_with_parents(dir, 0700) == 0 &&
           g_file_set_contents_full(path, id, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0600, NULL);
}

static void notice(const char *text) {
    gtk_label_set_text(GTK_LABEL(account.notice), text ? text : "");
    gtk_widget_set_visible(account.notice, text != NULL);
}

static void show_card(const char *title, const char *description, const char *primary,
                      const char *secondary, gboolean configure) {
    notice(NULL);
    gtk_label_set_text(GTK_LABEL(account.heading), title);
    gtk_label_set_text(GTK_LABEL(account.detail), description);
    gtk_widget_set_visible(account.setup, configure);
    gtk_button_set_label(GTK_BUTTON(account.primary), primary);
    gtk_button_set_label(GTK_BUTTON(account.secondary), secondary ? secondary : "");
    gtk_widget_set_visible(account.secondary, secondary != NULL);
    gtk_widget_set_tooltip_text(account.button, title);
    gtk_accessible_update_property(GTK_ACCESSIBLE(account.button),
                                   GTK_ACCESSIBLE_PROPERTY_LABEL, title, -1);
}

static void stop_attempt(void) {
    g_clear_handle_id(&account.timer, g_source_remove);
    if (account.attempt) g_cancellable_cancel(account.attempt);
    g_clear_object(&account.attempt);
    g_clear_pointer(&account.listener, bs_callback_free);
    g_clear_pointer(&account.request, bs_request_free);
}

static void signed_out(const char *issue) {
    stop_attempt();
    g_clear_pointer(&account.profile, bs_profile_free);
    gtk_widget_remove_css_class(account.button, "connected");
    gtk_label_set_text(GTK_LABEL(account.badge), issue ? "Retry" : "Sign in");
    show_card("Not signed in", "Use your Roblox account in BloodStudio. Only your public profile is requested.",
              "Sign in with your browser", "Configure…", FALSE);
    notice(issue);
}

static gboolean timeout(gpointer unused) {
    (void)unused;
    account.timer = 0;
    signed_out(account.profile ? "Session expired. Sign in again." : "Sign-in timed out. Please try again.");
    return G_SOURCE_REMOVE;
}

typedef struct {
    char *id, *code;
    BsRequest *request;
} Exchange;

static void free_exchange(gpointer data) {
    Exchange *x = data;
    bs_request_free(x->request);
    explicit_bzero(x->code, strlen(x->code));
    g_free(x->code);
    g_free(x->id);
    g_free(x);
}

static void exchange(GTask *task, gpointer source, gpointer data, GCancellable *cancel) {
    (void)source;
    Exchange *x = data;
    GError *error = NULL;
    BsProfile *p = bs_fetch_profile(x->id, x->code, x->request->verifier, cancel, &error);
    if (p) g_task_return_pointer(task, p, (GDestroyNotify)bs_profile_free);
    else g_task_return_error(task, error);
}

static void exchanged(GObject *source, GAsyncResult *result, gpointer data) {
    (void)source; (void)data;
    GTask *task = G_TASK(result);
    // Each attempt owns a different cancellable. A late reply cannot sign
    // somebody in after Cancel, after a retry or after closing the editor.
    if (g_task_get_cancellable(task) != account.attempt) return;
    g_autoptr(GError) error = NULL;
    BsProfile *p = g_task_propagate_pointer(task, &error);
    if (!p) { signed_out(error->message); return; }
    stop_attempt();
    account.profile = p;
    gint64 left = p->expires_at - g_get_monotonic_time();
    if (left <= 0) { signed_out("Session expired. Sign in again."); return; }
    account.timer = g_timeout_add((guint)((left + 999) / 1000), timeout, NULL);
    g_autofree char *handle = g_strdup_printf("@%s", p->username);
    g_autofree char *detail = g_strdup_printf("%s  ·  ID %s", handle, p->id);
    gtk_label_set_text(GTK_LABEL(account.badge), handle);
    gtk_widget_add_css_class(account.button, "connected");
    show_card(p->display, detail, "View Roblox profile", "Sign out", FALSE);
}

static void authorized(const char *code, const char *error, gpointer data) {
    if (data != account.attempt) return;
    if (!code) { signed_out(error); return; }
    Exchange *x = g_new0(Exchange, 1);
    x->id = g_strdup(account.client_id);
    x->code = g_strdup(code);
    x->request = g_steal_pointer(&account.request);
    g_clear_pointer(&account.listener, bs_callback_free);
    gtk_label_set_text(GTK_LABEL(account.badge), "Checking…");
    show_card("Signing in…", "Checking your Roblox profile.", "Cancel", NULL, FALSE);
    g_autoptr(GTask) task = g_task_new(NULL, account.attempt, exchanged, NULL);
    g_task_set_task_data(task, x, free_exchange);
    g_task_run_in_thread(task, exchange);
}

static void launched(GObject *source, GAsyncResult *result, gpointer data) {
    g_autoptr(GCancellable) attempt = data;
    if (gtk_uri_launcher_launch_finish(GTK_URI_LAUNCHER(source), result, NULL)) return;
    if (!account.owner || attempt != account.attempt) return;
    const char *issue = "Could not open your default browser. Check your desktop settings.";
    if (!attempt) notice(issue);
    else if (account.listener) signed_out(issue);
}

static void browse(const char *uri, GCancellable *attempt) {
    g_autoptr(GtkUriLauncher) launcher = gtk_uri_launcher_new(uri);
    gtk_uri_launcher_launch(launcher, account.owner, attempt, launched,
                            attempt ? g_object_ref(attempt) : NULL);
}

static void start(void) {
    g_autoptr(GError) error = NULL;
    account.request = bs_request_new(account.client_id, &error);
    if (!account.request) { signed_out(error->message); return; }
    account.attempt = g_cancellable_new();
    account.listener = bs_callback_new(account.request->state, authorized, account.attempt, &error);
    if (!account.listener) {
        signed_out("Cannot listen on localhost:53682. Close any other sign-in window and retry.");
        return;
    }
    account.timer = g_timeout_add_seconds(180, timeout, NULL);
    gtk_label_set_text(GTK_LABEL(account.badge), "Waiting…");
    show_card("Waiting for Roblox…", "Choose your account in the browser, then return to BloodStudio.",
              "Cancel", NULL, FALSE);
    browse(account.request->url, account.attempt);
}

static void configure(void) {
    show_card("Set up Roblox sign-in",
              "Register a public OAuth client for this local editor. Enable openid and profile. Use this redirect URI:",
              "Save & sign in", "Back", TRUE);
    gtk_editable_set_text(GTK_EDITABLE(account.client), account.client_id ? account.client_id : "");
    gtk_widget_grab_focus(account.client);
}

static void primary_clicked(GtkWidget *widget, gpointer data) {
    (void)widget; (void)data;
    if (account.attempt) { signed_out(NULL); return; }
    if (account.profile) {
        g_autofree char *uri = g_strdup_printf("https://www.roblox.com/users/%s/profile", account.profile->id);
        browse(uri, NULL);
        return;
    }
    if (gtk_widget_get_visible(account.setup)) {
        const char *id = gtk_editable_get_text(GTK_EDITABLE(account.client));
        if (!bs_client_id_valid(id)) { notice("Enter the numeric public Client ID."); return; }
        if (!save_id(id)) { notice("Could not save your Client ID. Check your settings folder."); return; }
        g_free(account.client_id);
        account.client_id = g_strdup(id);
    }
    if (!account.client_id) configure();
    else start();
}

static void secondary_clicked(GtkWidget *widget, gpointer data) {
    (void)widget; (void)data;
    if (account.attempt) return;
    if (account.profile || gtk_widget_get_visible(account.setup)) signed_out(NULL);
    else configure();
}

static void dashboard_clicked(GtkWidget *widget, gpointer data) {
    (void)widget; (void)data;
    browse(DASHBOARD, NULL);
}

static GtkWidget *add(GtkWidget *box, GtkWidget *child, const char *style) {
    gtk_box_append(GTK_BOX(box), child);
    if (style) gtk_widget_add_css_class(child, style);
    return child;
}

static GtkWidget *line(GtkWidget *box, const char *text, const char *style) {
    GtkWidget *w = add(box, gtk_label_new(text), style);
    gtk_label_set_xalign(GTK_LABEL(w), 0);
    gtk_label_set_wrap(GTK_LABEL(w), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(w), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(w), 36);
    return w;
}

static GtkWidget *action(GtkWidget *box, const char *text, GCallback handler) {
    GtkWidget *w = add(box, gtk_button_new_with_label(text), "account-action");
    g_signal_connect(w, "clicked", handler, NULL);
    return w;
}

GtkWidget *bs_account_button(GtkWindow *owner, GtkWidget *icon) {
    account.owner = owner;
    account.client_id = load_id();
    account.button = gtk_menu_button_new();
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    add(row, icon, NULL);
    account.badge = add(row, gtk_label_new(NULL), NULL);
    gtk_label_set_max_width_chars(GTK_LABEL(account.badge), 10);
    gtk_label_set_ellipsize(GTK_LABEL(account.badge), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(account.button, "account-toggle");
    gtk_widget_set_valign(account.button, GTK_ALIGN_CENTER);
    gtk_menu_button_set_child(GTK_MENU_BUTTON(account.button), row);
    account.popup = gtk_popover_new();
    gtk_popover_set_has_arrow(GTK_POPOVER(account.popup), FALSE);
    gtk_widget_set_halign(account.popup, GTK_ALIGN_END);
    gtk_widget_add_css_class(account.popup, "account-popup");
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(account.button), account.popup);
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 9);
    gtk_widget_set_size_request(card, 280, -1);
    gtk_popover_set_child(GTK_POPOVER(account.popup), card);
    line(card, "Roblox", "muted");
    account.heading = line(card, NULL, "account-title");
    account.detail = line(card, NULL, "muted");
    account.setup = add(card, gtk_box_new(GTK_ORIENTATION_VERTICAL, 8), NULL);
    GtkWidget *uri = line(account.setup, BS_REDIRECT_URI, "blue");
    gtk_label_set_selectable(GTK_LABEL(uri), TRUE);
    action(account.setup, "Open Creator Dashboard", G_CALLBACK(dashboard_clicked));
    line(account.setup, "Public Client ID", NULL);
    account.client = add(account.setup, gtk_entry_new(), NULL);
    g_signal_connect(account.client, "activate", G_CALLBACK(primary_clicked), NULL);
    gtk_entry_set_input_purpose(GTK_ENTRY(account.client), GTK_INPUT_PURPOSE_DIGITS);
    // Reject oversized pasted values instead of accepting a truncated ID.
    gtk_entry_set_max_length(GTK_ENTRY(account.client), 65);
    gtk_entry_set_placeholder_text(GTK_ENTRY(account.client), "Numbers only");
    gtk_accessible_update_property(GTK_ACCESSIBLE(account.client),
                                   GTK_ACCESSIBLE_PROPERTY_LABEL, "Public Client ID", -1);
    line(account.setup, "Never enter a secret, cookie or password here.", "muted");
    account.notice = line(card, NULL, "pink");
    account.primary = action(card, "", G_CALLBACK(primary_clicked));
    gtk_widget_add_css_class(account.primary, "account-primary");
    account.secondary = action(card, "", G_CALLBACK(secondary_clicked));
    signed_out(NULL);
    return account.button;
}

void bs_open_account(void) { gtk_menu_button_popup(GTK_MENU_BUTTON(account.button)); }
gboolean bs_account_visible(void) { return account.popup && gtk_widget_get_mapped(account.popup); }
void bs_account_close(void) {
    stop_attempt();
    g_clear_pointer(&account.profile, bs_profile_free);
    g_free(account.client_id);
    memset(&account, 0, sizeof account);
}

const char *bs_account_user_id(void) {
    return account.profile && g_get_monotonic_time() < account.profile->expires_at
        ? account.profile->id : NULL;
}
