// SPDX-License-Identifier: GPL-3.0-only
// One modal editor. Only the Blood event loop translates or commits text.
static GtkWindow *game_win;
static GtkTextBuffer *game_src, *game_out;
static GtkWidget *game_check, *game_insert, *game_notice;
static gboolean game_pending;
static GtkWidget *game_naval, *game_open, *game_save, *game_editor;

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
    gtk_widget_set_sensitive(game_editor,FALSE);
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
    if (writable) {
        g_autofree char *exe=g_file_read_link("/proc/self/exe",NULL);
        if (exe) {
            g_autofree char *dir=g_path_get_dirname(exe);
            g_autofree char *specs=g_build_filename(dir,"..","studio","native","languages",NULL);
            g_autoptr(GtkSourceLanguageManager) languages=gtk_source_language_manager_new();
            gtk_source_language_manager_prepend_search_path(languages,specs);
            GtkSourceLanguage *blood=gtk_source_language_manager_get_language(languages,"blood-gameplay");
            if (blood) {
                gtk_source_buffer_set_language(text,blood);
                g_object_set_data_full(G_OBJECT(text),"blood-languages",g_steal_pointer(&languages),g_object_unref);
            }
        }
    } else {
        GtkSourceLanguage *lua=gtk_source_language_manager_get_language(gtk_source_language_manager_get_default(),"lua");
        if(lua) gtk_source_buffer_set_language(text,lua);
        gtk_text_buffer_set_enable_undo(*buf,FALSE);
    }
    GtkWidget *view=gtk_source_view_new_with_buffer(text);
    if (writable) game_editor=view;
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view),writable);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view),TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view),GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(view),8);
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

// Load as an undoable edit to the draft only. Main changes on Apply.
static void game_read(const char *path) {
    g_autofree char *source=local_source(path,".blood",8192);
    if (!source || !*source) {
        gtk_label_set_text(GTK_LABEL(game_notice),"Source .blood vide, invalide ou supérieure à 8 Kio. Brouillon conservé.");
        return;
    }
    GtkTextIter start,end;
    gtk_text_buffer_begin_user_action(game_src);
    gtk_text_buffer_get_bounds(game_src,&start,&end);
    gtk_text_buffer_delete(game_src,&start,&end);
    gtk_text_buffer_get_start_iter(game_src,&start);
    gtk_text_buffer_insert(game_src,&start,source,-1);
    gtk_text_buffer_get_start_iter(game_src,&start);
    gtk_text_buffer_place_cursor(game_src,&start);
    gtk_text_buffer_end_user_action(game_src);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(game_editor),&start,0,TRUE,0,0);
    gtk_widget_grab_focus(game_editor);
}

static bool game_write(const char *path) {
    if (!path || !g_str_has_suffix(path,".blood") || gtk_text_buffer_get_char_count(game_src)>8192) return false;
    g_autofree char *source=game_text(game_src);
    size_t n=strlen(source);
    return n && n<=8192 && bs_save_copy((const uint8_t *)path,strlen(path),(const uint8_t *)source,n);
}

static void game_chosen(GObject *sender,GAsyncResult *result,gpointer data) {
    g_autoptr(GtkWindow) owner=GTK_WINDOW(data);
    GtkFileDialog *dialog=GTK_FILE_DIALOG(sender);
    bool save=gtk_file_dialog_get_initial_name(dialog)!=NULL;
    g_autoptr(GError) error=NULL;
    g_autoptr(GFile) file=save ? gtk_file_dialog_save_finish(dialog,result,&error)
                               : gtk_file_dialog_open_finish(dialog,result,&error);
    if (owner!=game_win || !gtk_window_get_child(owner) || game_pending) return;
    if (!file && g_error_matches(error,GTK_DIALOG_ERROR,GTK_DIALOG_ERROR_DISMISSED)) return;
    g_autofree char *path=file ? g_file_get_path(file) : NULL;
    if (!save) { game_read(path); return; }
    gtk_label_set_text(GTK_LABEL(game_notice),game_write(path) ? "Copie Blood enregistrée. Main reste inchangé."
        : "Écriture impossible. Choisissez un nouveau fichier .blood pour une source de 1 à 8 192 octets.");
}

static void game_file(GtkButton *button,gpointer unused) {
    (void)unused;
    if (game_pending || !game_win || mode) return;
    if (GTK_WIDGET(button)==game_naval) {
        g_autofree char *exe=g_file_read_link("/proc/self/exe",NULL);
        g_autofree char *folder=exe ? g_path_get_dirname(exe) : NULL;
        g_autofree char *path=folder ? g_build_filename(folder,"..","examples","naval.blood",NULL) : NULL;
        game_read(path);
        return;
    }
    g_autoptr(GtkFileDialog) dialog=gtk_file_dialog_new();
    gtk_file_dialog_set_modal(dialog,TRUE);
    if (GTK_WIDGET(button)==game_save) {
        gtk_file_dialog_set_initial_name(dialog,"gameplay.blood");
        gtk_file_dialog_save(dialog,game_win,NULL,game_chosen,g_object_ref(game_win));
    } else {
        g_autoptr(GtkFileFilter) filter=gtk_file_filter_new();
        gtk_file_filter_set_name(filter,"Blood (*.blood)");
        gtk_file_filter_add_pattern(filter,"*.blood");
        gtk_file_dialog_set_default_filter(dialog,filter);
        gtk_file_dialog_open(dialog,game_win,NULL,game_chosen,g_object_ref(game_win));
    }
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
    append(bar,wide(label("1 à 8 fonctions i32    ·    8 Kio","title")));
    game_naval=gtk_button_new_with_label("Exemple naval");
    game_open=gtk_button_new_with_label("Ouvrir…");
    game_save=gtk_button_new_with_label("Copie…");
    GtkWidget *files[]={game_naval,game_open,game_save};
    for (guint i=0;i<G_N_ELEMENTS(files);i++) {
        append(bar,files[i]);
        g_signal_connect(files[i],"clicked",G_CALLBACK(game_file),NULL);
    }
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
    gtk_widget_set_sensitive(game_editor,TRUE);
    g_autofree char *msg=copy_text(bytes,n);
    gtk_text_buffer_set_text(game_out,ok ? msg : "",-1);
    gtk_widget_set_sensitive(game_check,TRUE);
    gtk_widget_set_sensitive(game_insert,ok);
    gtk_label_set_text(GTK_LABEL(game_notice),ok ?
        "Traduction prête. Appelez la fonction souhaitée dans Main." : msg);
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
