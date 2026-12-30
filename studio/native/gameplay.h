// SPDX-License-Identifier: GPL-3.0-only
// One modal editor. Only the Blood event loop translates or commits text.
static GtkWindow *game_win;
static GtkTextBuffer *game_src, *game_out;
static GtkWidget *game_check, *game_insert, *game_notice;
static gboolean game_pending;

static char *game_text(GtkTextBuffer *b) {
    GtkTextIter start,end;
    gtk_text_buffer_get_bounds(b,&start,&end);
    return gtk_text_buffer_get_text(b,&start,&end,TRUE);
}

static void game_edited(GtkTextBuffer *b,gpointer unused) {
    (void)b; (void)unused;
    gtk_text_buffer_set_text(game_out,"",-1);
    gtk_widget_set_sensitive(game_insert,FALSE);
    gtk_label_set_text(GTK_LABEL(game_notice),"Source modifiée. Cliquez sur Traduire pour vérifier.");
}

static void game_action(GtkButton *button,gpointer unused) {
    (void)unused;
    if (game_pending || mode || !game_win) return;
    game_pending=TRUE;
    gtk_widget_set_sensitive(game_insert,FALSE);
    gtk_widget_set_sensitive(game_check,FALSE);
    post(GTK_WIDGET(button)==game_check ? 54 : 55,0,0,0);
}

static GtkWidget *game_pane(GtkTextBuffer **buf,const char *name,bool writable) {
    GtkWidget *side=box(true,8);
    append(side,label(name,"title"));
    g_autoptr(GtkSourceBuffer) text=gtk_source_buffer_new(NULL);
    *buf=GTK_TEXT_BUFFER(text);
    GtkSourceStyleScheme *scheme=gtk_source_style_scheme_manager_get_scheme(
        gtk_source_style_scheme_manager_get_default(),"Adwaita-dark");
    if (scheme) gtk_source_buffer_set_style_scheme(text,scheme);
    if (!writable) {
        GtkSourceLanguage *lua=gtk_source_language_manager_get_language(gtk_source_language_manager_get_default(),"lua");
        if(lua) gtk_source_buffer_set_language(text,lua);
        gtk_text_buffer_set_enable_undo(*buf,FALSE);
    }
    GtkWidget *view=gtk_source_view_new_with_buffer(text);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view),writable);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view),TRUE);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(view),12);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(view),8);
    gtk_source_view_set_tab_width(GTK_SOURCE_VIEW(view),4);
    gtk_source_view_set_show_line_numbers(GTK_SOURCE_VIEW(view),TRUE);
    gtk_source_view_set_auto_indent(GTK_SOURCE_VIEW(view),TRUE);
    gtk_source_view_set_insert_spaces_instead_of_tabs(GTK_SOURCE_VIEW(view),TRUE);
    GtkWidget *sw=gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sw),view);
    gtk_widget_set_vexpand(sw,TRUE);
    append(side,sw);
    return side;
}

static void game_done(GtkWindow *w,gpointer unused) {
    (void)w; (void)unused;
    game_win=NULL;
    game_src=game_out=NULL;
    game_pending=FALSE;
}

void bs_game_open(const uint8_t *source,size_t len) {
    if(game_win) return;
    game_win=GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(game_win,"Blood → Luau   ·   BloodStudio");
    gtk_window_set_default_size(game_win,1010,570);
    gtk_window_set_modal(game_win,TRUE);
    gtk_window_set_transient_for(game_win,win);
    gtk_window_set_destroy_with_parent(game_win,TRUE);
    g_signal_connect(game_win,"destroy",G_CALLBACK(game_done),NULL);
    GtkWidget *root=style(box(true,12),"shell");
    gtk_window_set_child(game_win,root);
    GtkWidget *body=box(true,12);
    gtk_widget_set_margin_top(body,18);
    gtk_widget_set_margin_bottom(body,18);
    gtk_widget_set_margin_start(body,18);
    gtk_widget_set_margin_end(body,18);
    append(root,body);
    GtkWidget *bar=box(false,12);
    append(bar,label("Blood","brand"));
    append(bar,wide(label("Fonction de jeu    /    i32    ·    let, if, else, return    ·    8 Kio","title")));
    game_check=style(gtk_button_new_with_label("Traduire"),"apply");
    append(bar,game_check);
    game_insert=style(gtk_button_new_with_label("Appliquer à Main"),"apply");
    append(bar,game_insert);
    append(body,bar);
    GtkWidget *paned=gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_paned_set_start_child(GTK_PANED(paned),game_pane(&game_src,"Source Blood",true));
    gtk_paned_set_end_child(GTK_PANED(paned),game_pane(&game_out,"Aperçu Luau    ·    lecture seule",false));
    gtk_paned_set_position(GTK_PANED(paned),470);
    gtk_widget_set_vexpand(paned,TRUE);
    append(body,paned);
    game_notice=short_label("caption");
    append(body,game_notice);
    append(body,label("Appliquer conserve la source en commentaire dans Main. Fermer sans appliquer abandonne les changements.","muted"));
    g_signal_connect(game_check,"clicked",G_CALLBACK(game_action),NULL);
    g_signal_connect(game_insert,"clicked",G_CALLBACK(game_action),NULL);
    g_signal_connect(game_src,"changed",G_CALLBACK(game_edited),NULL);
    gtk_text_buffer_set_text(game_src,(const char*)source,(int)len);
    gtk_window_present(game_win);
}

void bs_game_result(bool ok,const uint8_t *bytes,size_t n) {
    if (!game_win) return;
    game_pending=FALSE;
    g_autofree char *msg=copy_text(bytes,n);
    gtk_text_buffer_set_text(game_out,ok ? msg : "",-1);
    gtk_widget_set_sensitive(game_check,TRUE);
    gtk_widget_set_sensitive(game_insert,ok);
    gtk_label_set_text(GTK_LABEL(game_notice),ok ?
        "Traduction prête. Ajoutez un appel après la fonction dans Main pour l’utiliser." : msg);
}

void bs_game_apply(const uint8_t *bytes,size_t n) {
    if (!game_win) return;
    gtk_text_buffer_begin_user_action(buffer);
    GtkTextIter a,b;
    gtk_text_buffer_get_bounds(buffer,&a,&b);
    gtk_text_buffer_delete(buffer,&a,&b);
    gtk_text_buffer_get_start_iter(buffer,&a);
    gtk_text_buffer_insert(buffer,&a,(const char*)bytes,(int)n);
    gtk_text_buffer_get_start_iter(buffer,&a);
    gtk_text_buffer_place_cursor(buffer,&a);
    gtk_text_buffer_end_user_action(buffer);
    gtk_window_destroy(game_win);
}
