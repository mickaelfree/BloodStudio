// SPDX-License-Identifier: GPL-3.0-only
// Only labels and briefs provided by the Blood program are accepted.
static GtkStringList *mission_roles;
static GPtrArray *mission_briefs;

void bs_mission(const uint8_t *title, size_t n, const uint8_t *brief, size_t m) {
    if (!mission_roles) {
        mission_roles=gtk_string_list_new(NULL);
        mission_briefs=g_ptr_array_new_with_free_func(g_free);
    }
    g_autofree char *role=copy_text(title,n);
    gtk_string_list_append(mission_roles,role);
    g_ptr_array_add(mission_briefs,copy_text(brief,m));
}

static void mission_changed(GtkDropDown *roles, GParamSpec *spec, gpointer data) {
    (void)spec;
    guint index=gtk_drop_down_get_selected(roles);
    if (index >= mission_briefs->len) return;
    gtk_label_set_text(GTK_LABEL(data),g_ptr_array_index(mission_briefs,index));
}

static void copy_mission(GtkButton *button, gpointer data) {
    const char *brief=gtk_label_get_text(GTK_LABEL(data));
    if (*brief) gdk_clipboard_set_text(gtk_widget_get_clipboard(GTK_WIDGET(button)),brief);
}

void bs_missions(GtkWidget *body) {
    if (!mission_roles) return;
    GtkWidget *line=box(false,8);
    append(body,line);
    GtkWidget *roles=gtk_drop_down_new(G_LIST_MODEL(g_object_ref(mission_roles)),NULL);
    GtkWidget *copy=gtk_button_new_with_label("Copy brief");
    GtkWidget *expand=gtk_expander_new("Mission brief");
    GtkWidget *text=gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(text),TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(text),74);
    gtk_label_set_selectable(GTK_LABEL(text),TRUE);
    gtk_label_set_xalign(GTK_LABEL(text),0);
    gtk_expander_set_child(GTK_EXPANDER(expand),text);
    gtk_widget_set_hexpand(roles,TRUE);
    gtk_widget_set_valign(expand,GTK_ALIGN_CENTER);
    append(line,roles);
    append(line,copy);
    append(body,expand);
    g_signal_connect_object(roles,"notify::selected",G_CALLBACK(mission_changed),text,0);
    g_signal_connect_object(copy,"clicked",G_CALLBACK(copy_mission),text,0);
    mission_changed(GTK_DROP_DOWN(roles),NULL,text);
}
