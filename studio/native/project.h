// SPDX-License-Identifier: GPL-3.0-only
// A Roblox game open as a folder: one studio command at a time, and the code
// page. Decisions live in project.blood. A key never enters Blood or a log.
typedef struct {
    int32_t kind;
    char *root, *key;
    GPtrArray *args;
} StudioRun;

static GQueue runs;
static StudioRun *running;

static void run_free(StudioRun *run) {
    bs_forget(run->key);
    g_free(run->key);
    g_free(run->root);
    g_ptr_array_unref(run->args);
    g_free(run);
}

static void run_next(void);

// 122 carries the kind, then the folder and the JSON answer.
static void run_finish(const char *text) {
    StudioRun *run = g_steal_pointer(&running);
    g_autofree char *answer = g_strdup_printf("%s\n%s", run->root, text ? text : "");
    bs_path(122, answer);
    ((Input *)g_queue_peek_tail(&queue))->value = run->kind;
    run_free(run);
    run_next();
}

static void run_done(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    g_autofree char *text = NULL;
    g_subprocess_communicate_utf8_finish(G_SUBPROCESS(source), result, &text, NULL, NULL);
    run_finish(text);
}

static void run_next(void) {
    if (running || g_queue_is_empty(&runs)) return;
    running = g_queue_pop_head(&runs);
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
    // Only an upload or a download may see a key, typed here or already set.
    if (running->key) g_subprocess_launcher_setenv(launcher, "ROBLOX_API_KEY", running->key, TRUE);
    else if (running->kind < BS_RUN_PULL) g_subprocess_launcher_unsetenv(launcher, "ROBLOX_API_KEY");
    g_autoptr(GSubprocess) child = g_subprocess_launcher_spawnv(
        launcher, (const char *const *)running->args->pdata, NULL);
    bs_forget(running->key);
    if (!child) { run_finish(NULL); return; }
    g_subprocess_communicate_utf8_async(child, NULL, NULL, run_done, NULL);
}

bool bs_run_studio(int32_t kind, const char *const *args, const char *root, const char *key) {
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return false;
    g_autofree char *here = g_path_get_dirname(exe);
    StudioRun *run = g_new0(StudioRun, 1);
    run->kind = kind;
    run->root = g_strdup(root);
    run->key = g_strdup(key);
    run->args = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(run->args, g_build_filename(here, "studio", NULL));
    for (; *args; ++args) g_ptr_array_add(run->args, g_strdup(*args));
    g_ptr_array_add(run->args, NULL);
    g_queue_push_tail(&runs, run);
    run_next();
    return true;
}

bool bs_project_run(int32_t kind, const uint8_t *root, size_t rn, const uint8_t *verb, size_t vn) {
    // A periodic update never waits behind other work.
    if (kind == BS_RUN_SYNC && running) return false;
    g_autofree char *dir = copy_text(root, rn), *word = copy_text(verb, vn);
    g_auto(GStrv) words = g_strsplit(word, " ", 3);
    const char *args[] = {words[0], dir, words[1], words[1] ? words[2] : NULL, NULL};
    return bs_run_studio(kind, args, dir, NULL);
}

// True until Roblox has answered, even if the project is closed meanwhile.
bool bs_exchanging(void) {
    if (running && running->kind >= BS_RUN_PULL) return true;
    for (GList *l = runs.head; l; l = l->next) if (((StudioRun *)l->data)->kind >= BS_RUN_PULL) return true;
    return false;
}

void bs_command(int32_t kind) { post(kind, 0, 0, 0); }

static GtkWidget *code_view, *code_name, *code_save;

static bool code_modified(void) { return code_shown && gtk_text_buffer_get_modified(code_text); }

static void code_state(GtkTextBuffer *b, gpointer data) {
    (void)data;
    gtk_widget_set_sensitive(code_save, gtk_text_buffer_get_modified(b));
}

static void code_hide(void) {
    if (!code_shown) return;
    code_shown = false;
    gtk_text_buffer_set_text(code_text, "", 0);
    gtk_text_buffer_set_modified(code_text, FALSE);
    gtk_stack_set_visible_child(GTK_STACK(stack), canvas);
}

static void leave(int target) {
    if (target) bs_unmount_binary();
    else { code_hide(); gtk_widget_grab_focus(canvas); }
}

static void leave_answer(GObject *dialog, GAsyncResult *res, gpointer data) {
    if (gtk_alert_dialog_choose_finish(GTK_ALERT_DIALOG(dialog), res, NULL) == 1)
        leave(GPOINTER_TO_INT(data));
}

// 0 returns to the 3D view, 1 closes the project.
static void leave_request(int target) {
    if (!code_modified()) { leave(target); return; }
    g_autoptr(GtkAlertDialog) d = gtk_alert_dialog_new("Abandonner le code non enregistré ?");
    const char *options[] = {"Continuer à modifier", "Abandonner", NULL};
    gtk_alert_dialog_set_buttons(d, options);
    gtk_alert_dialog_set_cancel_button(d, 0);
    gtk_alert_dialog_set_default_button(d, 0);
    gtk_alert_dialog_choose(d, win, NULL, leave_answer, GINT_TO_POINTER(target));
}

void bs_close_binary(void) { leave_request(1); }

static void code_back(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    leave_request(0);
}

static void code_saved(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    // With nothing to save, it sends to Git what the window has just shown.
    post(126, 0, 0, 0);
}

static void code_build(void) {
    code_page = box(true, 0);
    style(code_page, "binary");
    GtkWidget *bar = style(box(false, 8), "panel-head");
    code_name = short_label("title");
    gtk_widget_set_margin_start(code_name, 8);
    append(bar, code_name);
    code_save = style(gtk_button_new_with_label("Enregistrer · Ctrl+S"), "apply");
    g_signal_connect(code_save, "clicked", G_CALLBACK(code_saved), NULL);
    append(bar, code_save);
    GtkWidget *back = gtk_button_new_with_label("Retour à la vue 3D");
    g_signal_connect(back, "clicked", G_CALLBACK(code_back), NULL);
    gtk_widget_set_margin_end(back, 8);
    append(bar, back);
    append(code_page, bar);
    GtkWidget *page_view = source_page(&code_view, &code_text);
    gtk_widget_set_vexpand(page_view, TRUE);
    append(code_page, page_view);
    g_signal_connect(code_text, "modified-changed", G_CALLBACK(code_state), NULL);
    gtk_stack_add_named(GTK_STACK(stack), code_page, "project-code");
}

void bs_code_open(const uint8_t *name, size_t nn, const uint8_t *text, size_t n) {
    if (n > G_MAXINT) return;
    if (!code_page) code_build();
    g_autofree char *heading = copy_text(name, nn), *body = copy_text(text, n);
    gtk_label_set_text(GTK_LABEL(code_name), heading);
    gtk_widget_set_tooltip_text(code_name, heading);
    code_shown = true;
    gtk_text_buffer_begin_irreversible_action(code_text);
    gtk_text_buffer_set_text(code_text, body, (int)n);
    gtk_text_buffer_end_irreversible_action(code_text);
    gtk_text_buffer_set_modified(code_text, FALSE);
    code_state(code_text, NULL);
    GtkTextIter start;
    gtk_text_buffer_get_start_iter(code_text, &start);
    gtk_text_buffer_place_cursor(code_text, &start);
    gtk_stack_set_visible_child(GTK_STACK(stack), code_page);
    gtk_widget_grab_focus(code_view);
}

bool bs_code_dirty(void) { return code_modified(); }
bool bs_code_shown(void) { return code_shown; }
void bs_code_clean(void) { if (code_shown) gtk_text_buffer_set_modified(code_text, FALSE); }
void bs_code_focus(void) { if (code_shown) gtk_widget_grab_focus(code_view); }

void bs_project_view(bool on) {
    project_view = on;
    if (!on) { code_hide(); return; }
    gtk_widget_set_sensitive(menu_strip, TRUE);
    gtk_widget_set_sensitive(test_bar, TRUE); // Play and Stop
}

static bool project_key(guint key, GdkModifierType state) {
    bool ctrl = state & GDK_CONTROL_MASK;
    key = gdk_keyval_to_lower(key);
    if (ctrl && key == GDK_KEY_s) { code_saved(NULL, NULL); return true; }
    if (code_shown && key == GDK_KEY_Escape) { leave_request(0); return true; }
    GtkWidget *focus = gtk_window_get_focus(win);
    // Text fields keep their own Delete and Undo.
    if (code_shown || !focus || GTK_IS_EDITABLE(focus) || GTK_IS_TEXT(focus) || GTK_IS_TEXT_VIEW(focus)) return false;
    if (key == GDK_KEY_Delete) { post(124, 0, 0, 0); return true; }
    if (ctrl && key == GDK_KEY_z) { post(125, 0, 0, 0); return true; }
    return false;
}

static void project_shutdown(void) {
    // A command already started ends by itself, without a window to tell.
    while (!g_queue_is_empty(&runs)) run_free(g_queue_pop_head(&runs));
}
