// SPDX-License-Identifier: GPL-3.0-only
// Only used by --project-test: tests/studio_roblox_editor.sh prepares the game
// and answers as the studio command. Nothing here reaches a network.
extern void *bs_binary_current(void);
extern bool bs_edit_test_pick(void *v, const char *name);
extern const char *bs_edit_test_name(void *v);
extern void bs_edit_test_type(void *v, int field, const char *text);
extern const char *bs_edit_test_text(void *v, int field);
extern void bs_edit_test_neon(void *v);
extern bool bs_edit_test_idle(void *v);
extern void bs_edit_test_orbit(void *v);
extern double bs_edit_test_view(void *v);
extern GtkWindow *bs_dialog_test(const char *folder, const char *place, const char *key, bool live, const char *verify, bool *ready);
extern void bs_dialog_test_send(void);
extern bool bs_dialog_test_agreed(void);

static const char *project_dir;

// Every line of Output since the last call that matched.
static bool asked_to_send;
static bool said(const char *text) {
    g_autoptr(GString) all = g_string_new(NULL);
    for (GtkWidget *w = message; w; w = gtk_widget_get_next_sibling(w)) {
        const char *line = gtk_label_get_text(GTK_LABEL(w));
        g_string_append_printf(all, "%s\n", line);
    }
    if (!strstr(all->str, text)) return false;
    // The question may come with the message before it: what is read now leaves the window.
    asked_to_send = strstr(all->str, "Ctrl+S encore pour envoyer") != NULL;
    request(76);
    return true;
}

static void close_notices(void) {
    g_autoptr(GList) tops = gtk_window_list_toplevels();
    for (GList *l = tops; l; l = l->next)
        if (GTK_IS_WINDOW(l->data) && l->data != win) gtk_window_destroy(l->data);
}

static bool capture_window(GtkWindow *w, const char *file) {
    static int tries;
    g_autofree char *path = g_build_filename(test_dir, file, NULL);
    if (bs_snapshot(w, path)) { tries = 0; return true; }
    require_test(++tries < 60, file);
    return false;
}

static void say_step(const char *text) { g_print("%s\n", text); fflush(stdout); }

static gboolean project_step(gpointer data) {
    (void)data;
    static int wait;
    static double view;
    static GtkWindow *dialog;
    bool ready = false;
    if (++wait >= 160) g_printerr("last message: %s\n", gtk_label_get_text(GTK_LABEL(message)));
    require_test(wait < 160, "project test timeout");
    void *v = bs_binary_current();
    int before = test_step;
    switch (test_step) {
    case 0:
        if (!v || !project_view || !said("Jeu Roblox ouvert")) break;
        require_test(gtk_widget_is_sensitive(menu_strip) && !gtk_widget_is_sensitive(buttons[9]), "only project commands");
        require_test(bs_edit_test_pick(v, "Door"), "Door in Explorer");
        bs_edit_test_orbit(v);
        test_step = 1;
        break;
    case 1:
        if (!bs_edit_test_idle(v) || !test_capture("project.png")) break;
        require_test(!strcmp(bs_edit_test_text(v, 1), "4.5"), "position shown");
        view = bs_edit_test_view(v);
        bs_edit_test_type(v, 7, "#F0565B");
        bs_edit_test_type(v, 8, "0,25");
        bs_edit_test_neon(v);
        post(123, 0, 0, 0);
        test_step = 2;
        break;
    case 2:
        if (!said("Modification enregistrée dans changes/editeur.edit") || !bs_edit_test_idle(v)) break;
        require_test(!strcmp(bs_edit_test_name(v), "Door"), "selection kept");
        require_test(!strcmp(bs_edit_test_text(v, 7), "#F0565B") && !strcmp(bs_edit_test_text(v, 8), "0.25"), "new values shown");
        require_test(bs_edit_test_view(v) == view, "camera kept");
        bs_edit_test_type(v, 1, "6.25");
        bs_edit_test_type(v, 4, "3");
        bs_edit_test_type(v, 8, "0.5");
        bs_edit_test_type(v, 0, "Big Door");
        post(123, 0, 0, 0);
        test_step = 3;
        break;
    case 3:
        if (!said("Modification enregistrée") || !bs_edit_test_idle(v)) break;
        require_test(!strcmp(bs_edit_test_name(v), "Big Door") && !strcmp(bs_edit_test_text(v, 1), "6.25"), "renamed and moved");
        if (!test_capture("project-edited.png")) { test_step = 31; break; }
        test_step = 4;
        break;
    case 31:
        if (test_capture("project-edited.png")) test_step = 4;
        break;
    case 4: // The build refuses this name: the file goes back.
        bs_edit_test_type(v, 0, "Refused");
        post(123, 0, 0, 0);
        test_step = 5;
        break;
    case 5:
        if (!said("Modification refusée, rien n’est changé.") || !bs_edit_test_idle(v)) break;
        require_test(bs_edit_test_pick(v, "Lamp"), "Lamp in Explorer");
        post(124, 0, 0, 0);
        test_step = 6;
        break;
    case 6:
        if (!said("Modification enregistrée") || !bs_edit_test_idle(v)) break;
        require_test(!bs_edit_test_pick(v, "Lamp"), "Lamp removed");
        post(125, 0, 0, 0);
        test_step = 7;
        break;
    case 7:
        if (!said("Modification annulée.") || !bs_edit_test_idle(v)) break;
        require_test(bs_edit_test_pick(v, "Lamp"), "Lamp is back");
        require_test(bs_edit_test_pick(v, "Main"), "Main in Explorer");
        post(127, 0, 0, 0);
        test_step = 8;
        break;
    case 8: {
        if (!code_shown || !test_capture("project-code.png")) break;
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(code_text, &end);
        gtk_text_buffer_insert(code_text, &end, "print(\"été\")\n", -1);
        require_test(project_key(GDK_KEY_s, GDK_CONTROL_MASK), "Ctrl+S");
        test_step = 9;
        break;
    }
    case 9: {
        if (!said("Modification enregistrée dans src/") || !bs_edit_test_idle(v)) break;
        require_test(code_shown && !code_modified() && gtk_window_get_focus(win) == code_view, "code page kept");
        test_step = 91;
        break;
    }
    case 91: // Nothing is online before the second Ctrl+S.
        if (!asked_to_send && !said("Ctrl+S encore pour envoyer")) break;
        asked_to_send = false;
        require_test(project_key(GDK_KEY_s, GDK_CONTROL_MASK), "Ctrl+S again");
        test_step = 92;
        break;
    case 92: {
        if (!said("publié sur Git")) break;
        say_step("code saved"); // Now somebody else changes the same script.
        test_step = 10;
        break;
    }
    case 10: {
        if (!said("Nouvelle version du jeu reçue.")) break;
        g_autofree char *text = game_text(code_text);
        require_test(strstr(text, "from Git") != NULL, "clean code follows its file");
        code_back(NULL, NULL);
        require_test(!code_shown, "back to 3D");
        post(98, 0, 0, 0);
        test_step = 11;
        break;
    }
    case 11: {
        dialog = bs_dialog_test("", "", "", false, "", &ready);
        if (!dialog) break;
        require_test(!ready, "a key is needed");
        bs_dialog_test("", "", "secret-draft", true, "12345", &ready);
        require_test(!ready, "wrong Place ID");
        test_step = 12;
        break;
    }
    case 12: {
        // Filling again would undo the layout that the picture needs.
        if (!capture_window(dialog, "project-push.png")) break;
        bs_dialog_test("", "", "secret-draft", false, "", &ready);
        require_test(ready, "draft ready");
        bs_dialog_test_send();
        test_step = 93;
        break;
    }
    case 93: {
        // The first press only reads. Another choice would take the agreement back.
        if (!bs_dialog_test_agreed()) break;
        bs_dialog_test_send();
        require_test(!bs_dialog_test("", "", "", false, "", &ready), "dialog closed");
        dialog = NULL;
        // The upload ends by emptying changes/: no edit may start before.
        post(125, 0, 0, 0);
        test_step = 32;
        break;
    }
    case 32:
        if (said("Attendez la réponse de Roblox")) test_step = 13;
        break;
    case 13:
        if (!said("Version 18 enregistrée en brouillon.")) break;
        close_notices();
        post(98, 0, 0, 0);
        test_step = 14;
        break;
    case 14:
        if (!bs_dialog_test("", "", "secret-live", true, "123456", &ready)) break;
        require_test(ready, "live ready");
        bs_dialog_test_send();
        test_step = 94;
        break;
    case 94:
        if (!bs_dialog_test_agreed()) break;
        bs_dialog_test_send();
        test_step = 15;
        break;
    case 15:
        if (!said("Version 19 publiée pour les joueurs.")) break;
        close_notices();
        post(125, 0, 0, 0);
        test_step = 33;
        break;
    case 33:
        if (!said("Rien à annuler depuis")) break;
        post(97, 0, 0, 0);
        test_step = 16;
        break;
    case 16: {
        if (!dialog) {
            dialog = bs_dialog_test(project_dir, "123456", "secret-pull", false, "", &ready);
            require_test(!dialog || ready, "pull ready");
            break;
        }
        if (!capture_window(dialog, "project-pull.png")) break;
        bs_dialog_test_send();
        asked_to_send = false; // That one was about the changes before this version.
        test_step = 17;
        break;
    }
    case 17:
        if (!bs_edit_test_idle(v) || !bs_edit_test_pick(v, "Tower")) break;
        // The version received goes to Git when it is asked.
        if (!asked_to_send && !said("Ctrl+S encore pour envoyer")) break;
        asked_to_send = false;
        require_test(project_key(GDK_KEY_s, GDK_CONTROL_MASK), "Ctrl+S sends");
        test_step = 95;
        break;
    case 95:
        if (!said("publié sur Git")) break;
        post(97, 0, 0, 0);
        test_step = 18;
        break;
    case 18:
        if (!bs_dialog_test(project_dir, "", "secret-conflict", false, "", &ready)) break;
        bs_dialog_test_send();
        test_step = 19;
        break;
    case 19:
        if (!said("Changé des deux côtés, rien n’est écrasé")) break;
        close_notices();
        bs_close_binary();
        test_step = 20;
        break;
    case 20:
        if (project_view || binary_dock || !gtk_widget_is_sensitive(buttons[9])) break;
        say_step("Project OK");
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}

void bs_project_test(const uint8_t *folder, size_t len) {
    test_dir = copy_text(folder, len);
    project_dir = g_getenv("BLOODSTUDIO_TEST_PROJECT");
    test_step = 0;
    g_timeout_add(50, project_step, NULL);
}
