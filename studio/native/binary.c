// SPDX-License-Identifier: GPL-3.0-only
// GTK view over a read-only snapshot decoded and validated in Blood.
#include <gtk/gtk.h>
#include <stdint.h>
#include <string.h>

extern GtkWindow *bs_owner(void);
extern void bs_publish_place(GtkWindow *win,const uint8_t *bytes,size_t len,const char *filename);

enum { PAGE_ROWS = 100, MAX_INDENT = 12 };

typedef struct {
    char *name, *class_name, *search;
    guint depth;
    int32_t id, parent;
} BinaryRow;

typedef struct {
    GtkWindow *window;
    GtkWidget *search, *scroll, *counts, *previous, *next;
    GPtrArray *rows, *filtered;
    GtkWidget *header;
    GBytes *snapshot;
    char *filename;
    guint start;
} BinaryView;

static void free_row(gpointer data) {
    BinaryRow *row = data;
    g_free(row->name);
    g_free(row->class_name);
    g_free(row->search);
    g_free(row);
}

static void free_view(gpointer data) {
    BinaryView *view = data;
    g_clear_pointer(&view->snapshot, g_bytes_unref);
    g_free(view->filename);
    g_ptr_array_unref(view->filtered);
    g_ptr_array_unref(view->rows);
    g_free(view);
}

static GtkWidget *cell(const char *text, const char *style) {
    // All file contents are plain text. GTK markup is never enabled.
    GtkWidget *label = gtk_label_new(text);
    gtk_widget_add_css_class(label, style);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_label_set_single_line_mode(GTK_LABEL(label), TRUE);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    return label;
}

static GtkWidget *line(GtkWidget *box, const char *style) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_add_css_class(row, style);
    gtk_box_append(GTK_BOX(box), row);
    return row;
}

static void add_column(GtkWidget *row, const char *text, int width, const char *style) {
    GtkWidget *label = cell(text, style);
    gtk_widget_set_size_request(label, width, -1);
    gtk_widget_set_tooltip_text(label, text);
    gtk_box_append(GTK_BOX(row), label);
}

static void refresh_page(BinaryView *view) {
    guint n = view->filtered->len;
    guint end = MIN(view->start + PAGE_ROWS, n);
    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(list, "dock");
    for (guint i = view->start; i < end; i++) {
        BinaryRow *item = g_ptr_array_index(view->filtered, i);
        GtkWidget *row = line(list, "group");
        GtkWidget *name = cell(*item->name ? item->name : "(sans nom)", "title");
        gtk_widget_set_hexpand(name, TRUE);
        gtk_widget_set_margin_start(name, 13 * MIN(item->depth, MAX_INDENT));
        g_autofree char *detail = g_strdup_printf("%s    ·    Niveau %u", item->name, item->depth);
        gtk_widget_set_tooltip_text(name, detail);
        gtk_box_append(GTK_BOX(row), name);
        add_column(row, item->class_name, 156, "field");
        g_autofree char *id = g_strdup_printf("%d", item->id);
        g_autofree char *parent = item->parent == -1 ? g_strdup("Racine") : g_strdup_printf("%d", item->parent);
        add_column(row, id, 100, "field");
        add_column(row, parent, 100, "field");
    }
    if (!n) {
        GtkWidget *empty = cell(view->rows->len ? "Aucune instance trouvée" : "Hiérarchie vide", "group");
        gtk_box_append(GTK_BOX(list), empty);
    }
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(view->scroll), list);
    gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(view->scroll)), 0);
    g_autofree char *counts = g_strdup_printf("%u – %u sur %u    ·    %u au total",
                                              n ? view->start + 1 : 0, end, n, view->rows->len);
    gtk_label_set_text(GTK_LABEL(view->counts), counts);
    gtk_widget_set_sensitive(view->previous, view->start != 0);
    gtk_widget_set_sensitive(view->next, end < n);
}

static void filter_rows(GtkSearchEntry *entry, gpointer data) {
    BinaryView *view = data;
    g_autofree char *query = g_utf8_casefold(gtk_editable_get_text(GTK_EDITABLE(entry)), -1);
    g_strstrip(query);
    g_ptr_array_set_size(view->filtered, 0);
    for (guint i = 0; i < view->rows->len; i++) {
        BinaryRow *row = g_ptr_array_index(view->rows, i);
        if (!*query || strstr(row->search, query))
            g_ptr_array_add(view->filtered, row);
    }
    view->start = 0;
    refresh_page(view);
}

static void change_page(GtkButton *button, gpointer data) {
    BinaryView *view = data;
    if (GTK_WIDGET(button) == view->previous && view->start >= PAGE_ROWS)
        view->start -= PAGE_ROWS;
    else if (GTK_WIDGET(button) == view->next && view->start + PAGE_ROWS < view->filtered->len)
        view->start += PAGE_ROWS;
    else
        return;
    refresh_page(view);
}

BinaryView *bs_binary_open(void) {
    BinaryView *view = g_new0(BinaryView, 1);
    view->rows = g_ptr_array_new_with_free_func(free_row);
    view->filtered = g_ptr_array_new();
    view->window = GTK_WINDOW(gtk_window_new());
    g_object_set_data_full(G_OBJECT(view->window), "binary-view", view, free_view);
    gtk_window_set_transient_for(view->window, bs_owner());
    gtk_window_set_destroy_with_parent(view->window, TRUE);
    gtk_window_set_modal(view->window, TRUE);
    gtk_window_set_default_size(view->window, 820, 540);
    gtk_window_set_title(view->window, "BloodStudio  /  Explorateur binaire");
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(body, "shell");
    gtk_window_set_child(view->window, body);
    gtk_widget_add_css_class(body, "binary");
    GtkWidget *header = view->header = line(body, "header");
    GtkWidget *brand = cell("BloodStudio", "brand");
    gtk_box_append(GTK_BOX(header), brand);
    GtkWidget *title = cell("Explorateur binaire", "title");
    gtk_widget_set_hexpand(title, TRUE);
    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), cell("Lecture seule", "play"));
    view->search = gtk_search_entry_new();
    gtk_search_entry_set_placeholder_text(GTK_SEARCH_ENTRY(view->search), "Rechercher un nom, une classe ou un identifiant");
    gtk_widget_set_margin_bottom(view->search, 7);
    gtk_box_append(GTK_BOX(body), view->search);
    GtkWidget *columns = line(body, "panel");
    GtkWidget *name = cell("Nom", "title");
    gtk_widget_set_hexpand(name, TRUE);
    gtk_box_append(GTK_BOX(columns), name);
    add_column(columns, "Classe", 156, "field");
    add_column(columns, "Identifiant", 100, "field");
    add_column(columns, "Parent", 100, "field");
    view->scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(view->scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(view->scroll, TRUE);
    gtk_box_append(GTK_BOX(body), view->scroll);
    GtkWidget *footer = line(body, "status");
    view->counts = cell("", "hint");
    gtk_widget_set_hexpand(view->counts, TRUE);
    gtk_box_append(GTK_BOX(footer), view->counts);
    view->previous = gtk_button_new_with_label("Précédent");
    view->next = gtk_button_new_with_label("Suivant");
    gtk_box_append(GTK_BOX(footer), view->previous);
    gtk_box_append(GTK_BOX(footer), view->next);
    g_signal_connect(view->search, "search-changed", G_CALLBACK(filter_rows), view);
    g_signal_connect(view->previous, "clicked", G_CALLBACK(change_page), view);
    g_signal_connect(view->next, "clicked", G_CALLBACK(change_page), view);
    return view;
}

void bs_binary_row(BinaryView *view, uint64_t depth, const uint8_t *name, size_t length,
                   const uint8_t *class_name, size_t class_length, int32_t id, int32_t parent) {
    BinaryRow *row = g_new0(BinaryRow, 1);
    row->name = length ? g_strndup((const char *)name, length) : g_strdup("");
    row->class_name = g_strndup((const char *)class_name, class_length);
    row->depth = (guint)depth;
    row->id = id;
    row->parent = parent;
    g_autofree char *key = g_strdup_printf("%s\n%s\n%d", row->name, row->class_name, row->id);
    row->search = g_utf8_casefold(key, -1);
    g_ptr_array_add(view->rows, row);
}

static void review_snapshot(GtkButton *button, gpointer data) {
    (void)button;
    BinaryView *view = data;
    gsize length = 0;
    const uint8_t *bytes = g_bytes_get_data(view->snapshot, &length);
    bs_publish_place(view->window, bytes, length, view->filename);
}

void bs_binary_place(BinaryView *view, const uint8_t *data, size_t length,
                     const uint8_t *name, size_t n) {
    if (!data || !length || !name || !n || view->snapshot) return;
    view->snapshot = g_bytes_new(data, length);
    view->filename = g_strndup((const char *)name, n);
    gtk_window_set_title(view->window, view->filename);
    GtkWidget *review = gtk_button_new_with_label("Publish .rbxl…");
    gtk_widget_add_css_class(review, "apply");
    gtk_widget_set_tooltip_text(review, "Envoyer une copie intégrale de ce fichier binaire");
    gtk_box_append(GTK_BOX(view->header), review);
    g_signal_connect(review, "clicked", G_CALLBACK(review_snapshot), view);
}

void bs_binary_show(BinaryView *view) {
    filter_rows(GTK_SEARCH_ENTRY(view->search), view);
    gtk_window_present(view->window);
    gtk_widget_grab_focus(view->search);
}
