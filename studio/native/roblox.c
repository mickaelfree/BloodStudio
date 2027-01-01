// SPDX-License-Identifier: GPL-3.0-only
// Dialogs that receive or send a game with the studio command. The key goes
// from its field to the environment of one child process, then is erased.
#include <string.h>
#include "project_ui.h"

extern GtkWindow *bs_owner(void);

typedef struct {
    GtkWindow *window;
    GtkWidget *lines, *folder, *place, *key, *live, *verify, *confirm, *next, *warning;
    char *root, *target, *yes;
    bool push, busy;
} Dialog;

static GtkWindow *open_dialog;

static void dialog_free(gpointer data) {
    Dialog *d = data;
    g_free(d->root);
    g_free(d->target);
    g_free(d->yes);
    g_free(d);
}

static char *borrowed(const uint8_t *text, size_t n) {
    return n ? g_strndup((const char *)text, n) : g_strdup("");
}

static GtkWidget *add(GtkWidget *box, GtkWidget *child) {
    gtk_box_append(GTK_BOX(box), child);
    return child;
}

static GtkWidget *paragraph(const char *text) {
    GtkWidget *w = gtk_label_new(text);
    gtk_label_set_wrap(GTK_LABEL(w), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(w), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(w), 60);
    gtk_label_set_xalign(GTK_LABEL(w), 0);
    return w;
}

static bool has_key(void) {
    const char *key = g_getenv("ROBLOX_API_KEY");
    return key && *key;
}

static const char *text_of(GtkWidget *w) { return gtk_editable_get_text(GTK_EDITABLE(w)); }

static void close_dialog(Dialog *d) {
    gtk_editable_set_text(GTK_EDITABLE(d->key), "");
    gtk_window_destroy(d->window);
}

static void cancel(GtkButton *button, gpointer data) {
    (void)button;
    close_dialog(data);
}

static gboolean closing(GtkWindow *window, gpointer data) {
    (void)window;
    close_dialog(data);
    return TRUE;
}

static bool publishing(Dialog *d) {
    return d->push && gtk_check_button_get_active(GTK_CHECK_BUTTON(d->live));
}

static void refresh(GtkWidget *w, gpointer data) {
    (void)w;
    Dialog *d = data;
    const char *key = text_of(d->key);
    bool ready = *key ? bs_key_ok(key) : has_key();
    if (d->push) {
        bool live = publishing(d);
        gtk_widget_set_visible(d->confirm, live);
        // Another key, place or public: what was shown is not agreed to any more.
        if (w) g_clear_pointer(&d->yes, g_free);
        gtk_button_set_label(GTK_BUTTON(d->next), d->busy ? "Lecture du jeu en ligne…" : !d->yes ? "Voir ce qui changerait" :
                             live ? "Publier pour les joueurs" : "Envoyer le brouillon");
        if (live) gtk_widget_add_css_class(d->next, "destructive-action");
        else gtk_widget_remove_css_class(d->next, "destructive-action");
        if (live) ready = ready && !strcmp(text_of(d->verify), d->target);
        ready = ready && !d->busy;
    } else {
        const char *place = text_of(d->place);
        ready = ready && *text_of(d->folder) && (!*place || bs_place_ok(place));
    }
    gtk_widget_set_sensitive(d->next, ready);
}

static void submit(GtkButton *button, gpointer data) {
    (void)button;
    Dialog *d = data;
    if (!gtk_widget_is_sensitive(d->next)) return;
    const char *typed = text_of(d->key);
    char *key = *typed ? g_strdup(typed) : NULL;
    bool ok;
    if (d->push) {
        bool live = publishing(d);
        const char *args[7] = {"push", d->root};
        int n = 2;
        if (live) { args[n++] = "--live"; args[n++] = d->target; }
        if (d->yes) { args[n++] = "--yes"; args[n++] = d->yes; }
        ok = bs_run_studio(live ? BS_RUN_LIVE : BS_RUN_DRAFT, args, d->root, key);
        if (ok && !d->yes) {
            // Nothing leaves at the first press: the dialog waits for what the studio shows.
            bs_forget(key);
            g_free(key);
            d->busy = true;
            refresh(NULL, d);
            return;
        }
    } else {
        const char *folder = text_of(d->folder), *place = text_of(d->place);
        const char *args[] = {"pull", folder, *place ? place : NULL, NULL};
        ok = bs_run_studio(BS_RUN_PULL, args, folder, key);
    }
    bs_forget(key);
    g_free(key);
    if (!ok) {
        gtk_label_set_text(GTK_LABEL(d->warning), "La commande studio ne peut pas être lancée.");
        return;
    }
    // Blood announces the work: 128 for a download, 129 for an upload.
    bs_command(d->push ? 129 : 128);
    close_dialog(d);
}

// What the studio has just shown. Without a revision, it cannot be sent.
void bs_push_agree(const uint8_t *revision, size_t rn, const uint8_t *words, size_t wn) {
    if (!open_dialog) return;
    Dialog *d = g_object_get_data(G_OBJECT(open_dialog), "dialog");
    if (!d->push || !d->busy) return;
    d->busy = false;
    g_clear_pointer(&d->yes, g_free);
    if (rn) d->yes = borrowed(revision, rn);
    g_autofree char *text = borrowed(words, wn);
    gtk_label_set_text(GTK_LABEL(d->warning), text);
    refresh(NULL, d);
}

static void field(GtkWidget *box, const char *caption, GtkWidget *input) {
    GtkWidget *label = paragraph(caption);
    add(box, label);
    add(box, input);
    gtk_accessible_update_relation(GTK_ACCESSIBLE(input), GTK_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL, -1);
}

static GtkWidget *start(Dialog *d, const char *title) {
    d->window = open_dialog = GTK_WINDOW(gtk_window_new());
    g_object_add_weak_pointer(G_OBJECT(open_dialog), (gpointer *)&open_dialog);
    g_object_set_data_full(G_OBJECT(d->window), "dialog", d, dialog_free);
    gtk_window_set_title(d->window, title);
    gtk_window_set_transient_for(d->window, bs_owner());
    gtk_window_set_destroy_with_parent(d->window, TRUE);
    gtk_window_set_modal(d->window, TRUE);
    gtk_window_set_default_size(d->window, 500, -1);
    g_signal_connect(d->window, "close-request", G_CALLBACK(closing), d);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(root, 20);
    gtk_widget_set_margin_bottom(root, 20);
    gtk_widget_set_margin_start(root, 20);
    gtk_widget_set_margin_end(root, 20);
    gtk_window_set_child(d->window, root);
    return root;
}

static void finish(Dialog *d, GtkWidget *root, const char *action) {
    d->key = gtk_password_entry_new();
    gtk_editable_set_enable_undo(GTK_EDITABLE(d->key), FALSE);
    field(root, has_key() ? "Clé Open Cloud · vide : celle de ROBLOX_API_KEY" :
                            "Clé Open Cloud · utilisée une fois, jamais enregistrée", d->key);
    g_signal_connect(d->key, "changed", G_CALLBACK(refresh), d);
    if (d->push) {
        d->live = gtk_check_button_new_with_label("Publier pour les joueurs au lieu d’un brouillon");
        add(root, d->live);
        g_signal_connect(d->live, "toggled", G_CALLBACK(refresh), d);
        d->confirm = add(root, gtk_box_new(GTK_ORIENTATION_VERTICAL, 6));
        d->verify = gtk_entry_new();
        gtk_entry_set_input_purpose(GTK_ENTRY(d->verify), GTK_INPUT_PURPOSE_DIGITS);
        g_autofree char *text = g_strdup_printf("Les joueurs recevront cette version. Retapez le Place ID %s pour confirmer.", d->target);
        field(d->confirm, text, d->verify);
        g_signal_connect(d->verify, "changed", G_CALLBACK(refresh), d);
    }
    d->warning = add(root, paragraph(""));
    GtkWidget *actions = add(root, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8));
    gtk_widget_set_halign(actions, GTK_ALIGN_END);
    GtkWidget *back = add(actions, gtk_button_new_with_label("Annuler"));
    g_signal_connect(back, "clicked", G_CALLBACK(cancel), d);
    d->next = add(actions, gtk_button_new_with_label(action));
    g_signal_connect(d->next, "clicked", G_CALLBACK(submit), d);
    refresh(NULL, d);
    gtk_window_present(d->window);
    // Otherwise the list of changes takes the focus and appears selected.
    gtk_widget_grab_focus(d->key);
    if (d->lines) gtk_label_select_region(GTK_LABEL(d->lines), 0, 0);
}

static void folder_chosen(GObject *source, GAsyncResult *result, gpointer data) {
    g_autoptr(GtkWindow) window = data;
    g_autoptr(GFile) file = gtk_file_dialog_select_folder_finish(GTK_FILE_DIALOG(source), result, NULL);
    g_autofree char *path = file ? g_file_get_path(file) : NULL;
    if (!path || window != open_dialog || !g_utf8_validate(path, -1, NULL)) return;
    Dialog *d = g_object_get_data(G_OBJECT(window), "dialog");
    gtk_editable_set_text(GTK_EDITABLE(d->folder), path);
}

static void choose_folder(GtkButton *button, gpointer data) {
    (void)button;
    Dialog *d = data;
    g_autoptr(GtkFileDialog) dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "Dossier du jeu");
    gtk_file_dialog_select_folder(dialog, d->window, NULL, folder_chosen, g_object_ref(d->window));
}

void bs_pull_dialog(const uint8_t *root, size_t rn, const uint8_t *place, size_t pn) {
    if (open_dialog) { gtk_window_present(open_dialog); return; }
    Dialog *d = g_new0(Dialog, 1);
    GtkWidget *box = start(d, "Recevoir depuis Roblox");
    add(box, paragraph("La première fois, le jeu est téléchargé dans ce dossier. Ensuite, la nouvelle version "
                       "est ajoutée sans écraser votre travail."));
    g_autofree char *folder = borrowed(root, rn), *id = borrowed(place, pn);
    d->folder = gtk_entry_new();
    gtk_widget_set_hexpand(d->folder, TRUE);
    gtk_editable_set_text(GTK_EDITABLE(d->folder), folder);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    add(row, d->folder);
    GtkWidget *browse = add(row, gtk_button_new_with_label("Choisir…"));
    g_signal_connect(browse, "clicked", G_CALLBACK(choose_folder), d);
    add(box, paragraph("Dossier du jeu"));
    add(box, row);
    d->place = gtk_entry_new();
    gtk_entry_set_input_purpose(GTK_ENTRY(d->place), GTK_INPUT_PURPOSE_DIGITS);
    gtk_editable_set_text(GTK_EDITABLE(d->place), id);
    field(box, "Place ID · le nombre dans l’adresse du jeu", d->place);
    g_signal_connect(d->folder, "changed", G_CALLBACK(refresh), d);
    g_signal_connect(d->place, "changed", G_CALLBACK(refresh), d);
    finish(d, box, "Recevoir");
}

void bs_push_dialog(const uint8_t *root, size_t rn, const uint8_t *place, size_t pn,
                    const uint8_t *summary, size_t sn, const uint8_t *changes, size_t cn) {
    if (open_dialog) { gtk_window_present(open_dialog); return; }
    Dialog *d = g_new0(Dialog, 1);
    d->push = true;
    d->root = borrowed(root, rn);
    d->target = borrowed(place, pn);
    GtkWidget *box = start(d, "Envoyer vers Roblox");
    g_autofree char *heading = borrowed(summary, sn), *list = borrowed(changes, cn);
    add(box, paragraph(heading));
    if (*list) {
        GtkWidget *lines = d->lines = paragraph(list);
        gtk_label_set_selectable(GTK_LABEL(lines), TRUE);
        gtk_widget_set_margin_start(lines, 8);
        gtk_widget_set_margin_top(lines, 6);
        gtk_widget_set_margin_bottom(lines, 6);
        GtkWidget *scroll = add(box, gtk_scrolled_window_new());
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
        gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(scroll), TRUE);
        // Long paths wrap: the natural height alone would hide the last line.
        int rows = 2;
        for (const char *c = list; *c && rows < 11; c++) rows += *c == '\n';
        gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll), rows * 20);
        gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(scroll), 220);
        gtk_scrolled_window_set_has_frame(GTK_SCROLLED_WINDOW(scroll), TRUE);
        gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), lines);
    }
    finish(d, box, "Envoyer le brouillon");
}

void bs_notice(const uint8_t *title, size_t tn, const uint8_t *detail, size_t dn) {
    g_autofree char *head = borrowed(title, tn), *body = borrowed(detail, dn);
    g_autoptr(GtkAlertDialog) d = gtk_alert_dialog_new("%s", head);
    gtk_alert_dialog_set_detail(d, body);
    gtk_alert_dialog_show(d, bs_owner());
}

// A list of script lines that stays open beside the window: results of a
// search, or the scripts that could not be converted.
extern void bs_script_event(int what, const char *text);
enum { SCRIPT_QUERY = 135, SCRIPT_OPEN_AT = 136 };
static GtkWindow *list_window;
static GtkWidget *list_heading, *list_rows, *list_query;

static void list_chosen(GtkListBox *box, GtkListBoxRow *row, gpointer data) {
    (void)box; (void)data;
    bs_script_event(SCRIPT_OPEN_AT, g_object_get_data(G_OBJECT(row), "place"));
}

static void list_search(GtkSearchEntry *entry, gpointer data) {
    (void)data;
    bs_script_event(SCRIPT_QUERY, text_of(GTK_WIDGET(entry)));
}

static void list_first(GtkSearchEntry *entry, gpointer data) {
    (void)entry; (void)data;
    GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(list_rows), 0);
    if (row) list_chosen(NULL, row, NULL);
}

static gboolean list_key(GtkEventControllerKey *keys, guint key, guint code, GdkModifierType state, gpointer data) {
    (void)keys; (void)code; (void)state; (void)data;
    if (key != GDK_KEY_Escape) return FALSE;
    gtk_window_close(list_window);
    return TRUE;
}

void bs_list_open(const uint8_t *title, size_t n, bool search) {
    if (list_window && search && list_query) {
        gtk_window_present(list_window);
        gtk_widget_grab_focus(list_query);
        return;
    }
    if (list_window) gtk_window_destroy(list_window);
    list_window = GTK_WINDOW(gtk_window_new());
    g_object_add_weak_pointer(G_OBJECT(list_window), (gpointer *)&list_window);
    g_autofree char *name = borrowed(title, n);
    gtk_window_set_title(list_window, name);
    gtk_window_set_transient_for(list_window, bs_owner());
    gtk_window_set_destroy_with_parent(list_window, TRUE);
    gtk_window_set_default_size(list_window, 640, 440);
    GtkEventController *keys = gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(keys, GTK_PHASE_CAPTURE);
    g_signal_connect(keys, "key-pressed", G_CALLBACK(list_key), NULL);
    gtk_widget_add_controller(GTK_WIDGET(list_window), keys);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_top(root, 12);
    gtk_widget_set_margin_bottom(root, 12);
    gtk_widget_set_margin_start(root, 12);
    gtk_widget_set_margin_end(root, 12);
    gtk_window_set_child(list_window, root);
    list_query = NULL;
    if (search) {
        list_query = add(root, gtk_search_entry_new());
        g_object_set(list_query, "placeholder-text", "Texte à chercher, en Blood et en Luau", NULL);
        g_signal_connect(list_query, "search-changed", G_CALLBACK(list_search), NULL);
        g_signal_connect(list_query, "activate", G_CALLBACK(list_first), NULL);
    }
    list_heading = add(root, paragraph(search ? "Tapez au moins 2 lettres." : ""));
    GtkWidget *scroll = add(root, gtk_scrolled_window_new());
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_has_frame(GTK_SCROLLED_WINDOW(scroll), TRUE);
    list_rows = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(list_rows), GTK_SELECTION_BROWSE);
    g_signal_connect(list_rows, "row-activated", G_CALLBACK(list_chosen), NULL);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), list_rows);
    gtk_window_present(list_window);
    if (list_query) gtk_widget_grab_focus(list_query);
}

// One line per row: file, line and text, separated by tabs.
void bs_list_fill(const uint8_t *heading, size_t hn, const uint8_t *rows, size_t rn) {
    if (!list_window) return;
    g_autofree char *head = borrowed(heading, hn), *all = borrowed(rows, rn);
    gtk_label_set_text(GTK_LABEL(list_heading), head);
    for (GtkListBoxRow *row; (row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(list_rows), 0));)
        gtk_list_box_remove(GTK_LIST_BOX(list_rows), GTK_WIDGET(row));
    g_auto(GStrv) lines = g_strsplit(all, "\n", -1);
    for (char **line = lines; *line; ++line) {
        g_auto(GStrv) part = g_strsplit(*line, "\t", 3);
        if (g_strv_length(part) != 3) continue;
        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        gtk_widget_set_margin_top(box, 5);
        gtk_widget_set_margin_bottom(box, 5);
        gtk_widget_set_margin_start(box, 8);
        gtk_widget_set_margin_end(box, 8);
        g_autofree char *where = strcmp(part[1], "0") ? g_strdup_printf("%s  ·  ligne %s", part[0], part[1]) : g_strdup(part[0]);
        GtkWidget *place = add(box, paragraph(where));
        gtk_widget_add_css_class(place, "heading");
        add(box, paragraph(part[2]));
        GtkWidget *row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
        g_object_set_data_full(G_OBJECT(row), "place", g_strdup_printf("%s\t%s", part[0], part[1]), g_free);
        gtk_list_box_append(GTK_LIST_BOX(list_rows), row);
    }
}

// Only used by the test of the script tools.
GtkWindow *bs_list_test(const char *query, int *count) {
    if (!list_window) return NULL;
    if (query && list_query) gtk_editable_set_text(GTK_EDITABLE(list_query), query);
    for (*count = 0; gtk_list_box_get_row_at_index(GTK_LIST_BOX(list_rows), *count);) ++*count;
    return list_window;
}
void bs_list_test_choose(int row) { list_chosen(NULL, gtk_list_box_get_row_at_index(GTK_LIST_BOX(list_rows), row), NULL); }

// Only used by --project-test. Fills the open dialog and tells if it can be sent.
GtkWindow *bs_dialog_test(const char *folder, const char *place, const char *key, bool live, const char *verify, bool *ready) {
    if (!open_dialog) return NULL;
    Dialog *d = g_object_get_data(G_OBJECT(open_dialog), "dialog");
    gtk_editable_set_text(GTK_EDITABLE(d->key), key);
    if (d->push) {
        gtk_check_button_set_active(GTK_CHECK_BUTTON(d->live), live);
        gtk_editable_set_text(GTK_EDITABLE(d->verify), verify);
    } else {
        gtk_editable_set_text(GTK_EDITABLE(d->folder), folder);
        gtk_editable_set_text(GTK_EDITABLE(d->place), place);
    }
    *ready = gtk_widget_is_sensitive(d->next);
    return open_dialog;
}
// What would change is shown, and the button now sends it.
bool bs_dialog_test_agreed(void) {
    Dialog *d = open_dialog ? g_object_get_data(G_OBJECT(open_dialog), "dialog") : NULL;
    return d && d->yes && *gtk_label_get_text(GTK_LABEL(d->warning)) && gtk_widget_is_sensitive(d->next);
}
void bs_dialog_test_send(void) {
    Dialog *d = g_object_get_data(G_OBJECT(open_dialog), "dialog");
    g_signal_emit_by_name(d->next, "clicked");
}
