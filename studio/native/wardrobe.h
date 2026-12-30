// SPDX-License-Identifier: GPL-3.0-only
// GTK controls for the local Play outfit and explicit R15 script insertion.
// No network operation is scheduled by opening, applying or saving the dialog.
#pragma once
#include "wardrobe_api.h"

typedef struct {
    guint64 user, ids[8];
    gboolean tinted, override[8];
    guint32 colors[6];
} Fitting;

static Fitting worn, staged, submitted;
static GtkWindow *fitting_win;
static GCancellable *fitting_job;
static GtkWidget *fit_status, *fit_summary, *fit_profile, *fit_query, *fit_asset, *fit_type;
static GtkWidget *fit_results, *fit_export, *fit_apply, *fit_consent;
static const char *fit_names[] = {"Chapeau", "Cheveux", "Visage", "Cou",
                                  "Épaules", "Devant", "Dos", "Taille", NULL};

uint64_t bs_outfit_value(int32_t index) {
    if (index == 0) return submitted.user;
    if (index == 1) return submitted.tinted != 0;
    if (index >= 2 && index < 8) return submitted.colors[index-2];
    if (index >= 8 && index < 16) return submitted.ids[index-8];
    if (index >= 16 && index < 24) return submitted.override[index-16] != 0;
    return 0;
}

static void fitting_cancel(void) {
    if (fitting_job) g_cancellable_cancel(fitting_job);
    g_clear_object(&fitting_job);
}

static void fitting_close(void) {
    fitting_cancel();
    if (fitting_win) gtk_window_destroy(fitting_win);
    fitting_win = NULL;
    staged = (Fitting){0};
}

static gboolean fit_dismiss(GtkWindow *window, gpointer data) {
    (void)window; (void)data;
    fitting_close();
    return TRUE;
}

static void fit_message(const char *text) {
    gtk_label_set_text(GTK_LABEL(fit_status), text);
}

static void fit_sensitivity(void) {
    gtk_widget_set_sensitive(fit_export, !fitting_job && !gtk_text_buffer_get_char_count(buffer) &&
        gtk_check_button_get_active(GTK_CHECK_BUTTON(fit_consent)));
    gtk_widget_set_sensitive(fit_apply, !fitting_job);
}

static void fit_check(GtkCheckButton *button, gpointer data) {
    (void)button; (void)data;
    fit_sensitivity();
}

static void fit_update(void) {
    g_autoptr(GString) t = g_string_new("Tenue  ·  ");
    if (staged.user) g_string_append_printf(t, "Profil %" G_GUINT64_FORMAT, staged.user);
    else g_string_append(t, "Personnage local");
    for (int i=0; i<8; ++i) if (staged.ids[i])
        g_string_append_printf(t, "   %s %" G_GUINT64_FORMAT "%s", fit_names[i],
                               staged.ids[i], staged.override[i] ? " +" : "");
    gtk_label_set_text(GTK_LABEL(fit_summary), t->str);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(fit_consent), FALSE);
    fit_sensitivity();
}

static guint64 fit_number(const char *text) {
    if (!text || !*text || *text=='0' || strlen(text)>16 || text[strspn(text,"0123456789")]) return 0;
    guint64 n = g_ascii_strtoull(text, NULL, 10);
    return n <= G_GUINT64_CONSTANT(9007199254740991) ? n : 0;
}

static void fit_pick(guint i, guint64 id) {
    if (!id || i>=8) { fit_message("Saisissez un identifiant numérique valide."); return; }
    for (int j=0; j<8; ++j) if (j!=(int)i && staged.ids[j]==id) {
        fit_message("Cet objet figure déjà dans une autre catégorie."); return;
    }
    fitting_cancel();
    staged.ids[i] = id;
    staged.override[i] = TRUE;
    fit_update();
    fit_message("Accessoire ajouté (+). Il remplace la catégorie correspondante du PNJ.");
}

static void fit_choose(GtkButton *button, gpointer data) {
    (void)data;
    BsWardrobeItem *item = g_object_get_data(G_OBJECT(button),"selection");
    fit_pick(item->type==8 ? 0 : item->type-40, item->id);
}

static GtkWidget *fit_button(GtkWidget *row, const char *caption, GCallback cb, int action) {
    GtkWidget *w = gtk_button_new_with_label(caption);
    gtk_box_append(GTK_BOX(row),w);
    g_signal_connect(w,"clicked",cb,GINT_TO_POINTER(action));
    return w;
}

static GtkWidget *fit_line(GtkWidget *body) {
    GtkWidget *row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    gtk_box_append(GTK_BOX(body),row);
    return row;
}

static void fit_clear_rows(void) {
    GtkWidget *w;
    while ((w=gtk_widget_get_first_child(fit_results))) gtk_box_remove(GTK_BOX(fit_results),w);
}

static void fit_load(GObject *source, GAsyncResult *response, gpointer data) {
    (void)source;
    g_autofree char *profile=data;
    g_autoptr(GError) err=NULL;
    g_autofree BsWardrobeResult *r=bs_wardrobe_finish(response,&err);
    if (!fitting_win || !fitting_job || g_task_get_cancellable(G_TASK(response))!=fitting_job) return;
    g_clear_object(&fitting_job);
    fit_sensitivity();
    if (!r) {
        fit_message(profile ? "Profil indisponible. Tenue conservée. Vous pouvez encore saisir un ID d’objet."
                            : "Catalogue indisponible. Vous pouvez encore saisir un ID d’objet.");
        return;
    }
    if (profile) {
        staged=(Fitting){.user=fit_number(profile),.tinted=r->has_colors};
        if (r->has_colors) memcpy(staged.colors,r->rgb,sizeof staged.colors);
        for (guint k=0;k<r->count;k++) {
            int i=r->items[k].type==8 ? 0 : r->items[k].type-40;
            if (i>=0 && i<8 && !staged.ids[i]) staged.ids[i]=r->items[k].id;
        }
        fit_update();
        fit_message(r->has_colors ? "Profil chargé. L’aperçu conserve un objet par catégorie."
                                  : "Accessoires chargés. Couleurs du corps indisponibles.");
    } else {
        fit_clear_rows();
        for (guint k=0;k<r->count;k++) {
            BsWardrobeItem *item=&r->items[k];
            int i=item->type==8 ? 0 : item->type-40;
            if (i<0 || i>=8) continue;
            GtkWidget *row=fit_line(fit_results);
            g_autofree char *caption=g_strdup_printf("%s    ·    %s    ·    %" G_GINT64_FORMAT,
                                                    item->name,fit_names[i],item->id);
            GtkWidget *name=gtk_label_new(caption);
            gtk_label_set_xalign(GTK_LABEL(name),0);
            gtk_label_set_ellipsize(GTK_LABEL(name),PANGO_ELLIPSIZE_END);
            gtk_widget_set_hexpand(name,TRUE);
            gtk_widget_set_tooltip_text(name,caption);
            gtk_box_append(GTK_BOX(row),name);
            GtkWidget *try_on=fit_button(row,"Essayer",G_CALLBACK(fit_choose),0);
            g_object_set_data_full(G_OBJECT(try_on),"selection",g_memdup2(item,sizeof *item),g_free);
        }
        fit_message(r->count ? "Choisissez un accessoire. Aucun achat ni changement du compte."
                             : "Aucun accessoire rigide compatible dans les résultats.");
    }
}

static void fit_lookup(GtkButton *button, gpointer data) {
    (void)button;
    int action=GPOINTER_TO_INT(data);
    const char *text=action==1 ? bs_account_user_id() :
        gtk_editable_get_text(GTK_EDITABLE(action==2 ? fit_profile : fit_query));
    if (action && !fit_number(text)) { fit_message("Connectez-vous ou saisissez un ID de joueur valide."); return; }
    if (!action && !*text) { fit_message("Saisissez un mot-clé."); return; }
    fitting_cancel();
    fitting_job=g_cancellable_new();
    fit_sensitivity();
    fit_clear_rows();
    fit_message("Lecture des données publiques sur Roblox…");
    if (action) bs_wardrobe_avatar(text,fitting_job,fit_load,g_strdup(text));
    else bs_wardrobe_search(text,fitting_job,fit_load,NULL);
}

static void fit_action(GtkButton *button, gpointer data) {
    (void)button;
    int action=GPOINTER_TO_INT(data);
    if (action==1) {
        fit_pick(gtk_drop_down_get_selected(GTK_DROP_DOWN(fit_type)),
                 fit_number(gtk_editable_get_text(GTK_EDITABLE(fit_asset))));
        return;
    }
    if (action==2) {
        fitting_cancel();
        staged=(Fitting){0};
        fit_clear_rows();
        fit_update();
        fit_message("Tenue par défaut. Cliquez sur Appliquer pour la conserver.");
        return;
    }
    if (mode || binary_dock || fitting_job) return;
    if (action==111 && (gtk_text_buffer_get_char_count(buffer) ||
        !gtk_check_button_get_active(GTK_CHECK_BUTTON(fit_consent)))) return;
    if (action==110) worn=staged;
    submitted=staged;
    fitting_close();
    post(action,0,0,0);
}

static GtkWidget *fit_entry(GtkWidget *row, const char *hint, int limit) {
    GtkWidget *w=gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(w),hint);
    gtk_entry_set_max_length(GTK_ENTRY(w),limit);
    gtk_widget_set_hexpand(w,TRUE);
    gtk_box_append(GTK_BOX(row),w);
    return w;
}

static GtkWidget *fit_note(GtkWidget *body, const char *caption) {
    GtkWidget *w=gtk_label_new(caption);
    gtk_label_set_xalign(GTK_LABEL(w),0);
    gtk_label_set_wrap(GTK_LABEL(w),TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(w),68);
    gtk_box_append(GTK_BOX(body),w);
    return w;
}

void bs_fitting(void) {
    if (binary_dock || mode) return;
    if (fitting_win) { gtk_window_present(fitting_win); return; }
    staged=worn;
    fitting_win=GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(fitting_win,"Avatar  ·  BloodStudio");
    gtk_window_set_transient_for(fitting_win,win);
    gtk_window_set_modal(fitting_win,TRUE);
    gtk_window_set_default_size(fitting_win,620,550);
    g_signal_connect(fitting_win,"close-request",G_CALLBACK(fit_dismiss),NULL);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_VERTICAL,11);
    gtk_widget_set_margin_top(body,18); gtk_widget_set_margin_bottom(body,18);
    gtk_widget_set_margin_start(body,20); gtk_widget_set_margin_end(body,20);
    gtk_window_set_child(fitting_win,body);
    gtk_widget_add_css_class(fit_note(body,"Avatar et accessoires"),"title-2");
    fit_note(body,"F5 et F7 affichent des formes simplifiées. Roblox charge les vrais modèles dans le jeu. "
                  "Seuls les boutons de recherche et de profil contactent Roblox.");
    GtkWidget *row=fit_line(body);
    fit_profile=fit_entry(row,"ID public du joueur",16);
    fit_button(row,"Charger le profil",G_CALLBACK(fit_lookup),2);
    GtkWidget *mine=fit_button(row,"Mon avatar",G_CALLBACK(fit_lookup),1);
    gtk_widget_set_sensitive(mine,fit_number(bs_account_user_id())!=0);
    gtk_widget_set_tooltip_text(mine,"Connectez votre compte Roblox depuis la barre supérieure.");
    row=fit_line(body);
    fit_query=fit_entry(row,"Chercher un accessoire Roblox",64);
    fit_button(row,"Rechercher",G_CALLBACK(fit_lookup),0);
    GtkWidget *scroll=gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll,TRUE);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll),105);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    fit_results=gtk_box_new(GTK_ORIENTATION_VERTICAL,5);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll),fit_results);
    gtk_box_append(GTK_BOX(body),scroll);
    row=fit_line(body);
    fit_type=gtk_drop_down_new_from_strings(fit_names);
    gtk_box_append(GTK_BOX(row),fit_type);
    fit_asset=fit_entry(row,"ID d’objet, hors ligne",16);
    fit_button(row,"Essayer",G_CALLBACK(fit_action),1);
    fit_summary=fit_note(body,"");
    fit_status=fit_note(body,gtk_text_buffer_get_char_count(buffer) ?
        "Main contient du code. L’insertion de PNJ est désactivée pour le préserver." :
        "Appliquer modifie le joueur 1 en mémoire. Aucun script ne démarre ici.");
    fit_consent=gtk_check_button_new_with_label("Inclure les ID du profil et des objets choisis dans le script Main");
    g_signal_connect(fit_consent,"toggled",G_CALLBACK(fit_check),NULL);
    gtk_box_append(GTK_BOX(body),fit_consent);
    row=fit_line(body);
    fit_button(row,"Réinitialiser",G_CALLBACK(fit_action),2);
    fit_export=fit_button(row,"Insérer un PNJ R15",G_CALLBACK(fit_action),111);
    fit_apply=fit_button(row,"Appliquer au joueur 1",G_CALLBACK(fit_action),110);
    gtk_widget_add_css_class(fit_apply,"suggested-action");
    fit_update();
    gtk_window_present(fitting_win);
}
