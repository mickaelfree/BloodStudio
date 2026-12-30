// SPDX-License-Identifier: GPL-3.0-only
// Included by gtk.c. Only event 89 crosses into the scene editor. No project
// file is opened here, and changing the input invalidates all export actions.
#include <glib/gstdio.h>
#include <math.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

extern bool bs_save_copy(const uint8_t *, size_t, const uint8_t *, size_t);

typedef struct {
    GtkWindow *window;
    GtkTextBuffer *source;
    GtkWidget *picker, *editor, *placement, *picture, *placeholder;
    GtkWidget *generate, *insert, *save, *spinner, *notice, *state;
    GtkWidget *numbers[4], *load_source, *save_source;
    GPtrArray *drafts;
    guint selected;
    char *bridge, *folder;
    gboolean busy, valid, saving, source_copy;
} ScultaPanel;

static GtkWindow *sculta_window;

static const char sculta_css[] =
".sculta-window {background:#191a1f;color:#f1f3f8;font:13px 'Inter',sans-serif;}"
".sculta-window .sc-title {font-size:20px;font-weight:700;}"
".sculta-window .sc-sub {color:#b4b8c5;font-size:12px;}"
".sculta-window .sc-panel {background:#141519;border-radius:8px;border:1px solid #383b45;}"
".sculta-window .sc-panel-head {padding:10px 12px;border-bottom:1px solid #343741;}"
".sculta-window .sc-heading {font-weight:600;color:#f1f3f8;}"
".sculta-window .sc-caption {font:12px monospace;color:#9bb8ff;}"
".sculta-window .sc-state {font-size:12px;color:#b9c9f2;}"
".sculta-window .sc-ok {color:#73dfba;}"
".sculta-window .sc-error {color:#ffac9e;}"
".sculta-window .sc-stage {background:#101116;border-radius:0 0 8px 8px;}"
".sculta-window .sc-footer {background:#202227;border-top:1px solid #383b45;padding:14px 18px;}"
".sculta-window .sc-btn,.sculta-window dropdown > button {min-height:32px;padding:1px 12px;"
"border:1px solid #414551;border-radius:6px;color:#f1f3f8;background:#2c2f38;box-shadow:none;}"
".sculta-window .sc-minor {padding:2px 6px;min-height:22px;font-size:12px;background:none;"
"border:0;box-shadow:none;color:#b1c7ff;border-radius:4px;}"
".sculta-window .sc-minor:hover {background:#2c354b;color:#e4edff;}"
".sculta-window .sc-minor:disabled {opacity:0.48;}"
".sculta-window .sc-btn:hover,.sculta-window dropdown > button:hover {background:#3a3f4c;}"
".sculta-window .sc-btn:disabled {opacity:0.48;}"
".sculta-window .sc-primary {background:#355fef;border-color:#446cfe;color:white;font-weight:600;}"
".sculta-window .sc-primary:hover {background:#4b73ff;}"
".sculta-window spinbutton {background:#252831;color:#f1f3f8;border-radius:5px;border:1px solid #414551;}"
".sculta-window spinbutton text {min-height:30px;padding:0 7px;}"
".sculta-window spinbutton button {background:#30333c;color:#dce1ed;min-width:24px;padding:0;}"
".sculta-window spinbutton:focus-within {border-color:#6f90ff;}"
".sculta-window .sc-code {font:14px monospace;}"
".sculta-window paned > separator {background:none;min-width:14px;}"
".sculta-window paned > separator:hover {background:#303440;}";

static void sculta_cleanup(ScultaPanel *s) {
    if (!s->folder) return;
    // The bridge receives a fresh private directory for each generation.
    // Unlink only its direct children, never follow links or recurse.
    g_autoptr(GDir) dir = g_dir_open(s->folder, 0, NULL);
    if (dir) {
        const char *entry;
        while ((entry = g_dir_read_name(dir))) {
            g_autofree char *path = g_build_filename(s->folder, entry, NULL);
            g_unlink(path);
        }
    }
    g_rmdir(s->folder);
    g_clear_pointer(&s->folder, g_free);
}

static void sculta_free(gpointer data) {
    ScultaPanel *s = data;
    sculta_cleanup(s);
    g_ptr_array_unref(s->drafts);
    g_free(s->bridge);
    g_free(s);
}

static void sculta_note(ScultaPanel *s, const char *text, gboolean error) {
    gtk_widget_remove_css_class(s->notice, "sc-error");
    if (error) style(s->notice, "sc-error");
    gtk_label_set_text(GTK_LABEL(s->notice), text);
    gtk_widget_set_tooltip_text(s->notice, text);
}

static void sculta_controls(ScultaPanel *s) {
    gboolean idle = !s->busy && !s->saving;
    gboolean editable = idle && gtk_text_buffer_get_char_count(s->source) > 0;
    gtk_widget_set_sensitive(s->editor, idle);
    gtk_widget_set_sensitive(s->picker, idle);
    gtk_widget_set_sensitive(s->placement, idle);
    gtk_widget_set_sensitive(s->generate, editable);
    gtk_widget_set_sensitive(s->load_source, idle);
    gtk_widget_set_sensitive(s->save_source, editable);
    gtk_widget_set_sensitive(s->insert, idle && s->valid && !mode);
    gtk_widget_set_sensitive(s->save, idle && s->valid);
    gtk_widget_set_visible(s->spinner, s->busy);
    gtk_widget_set_visible(s->placeholder, !s->valid && !s->busy);
    gtk_spinner_set_spinning(GTK_SPINNER(s->spinner), s->busy);
    gtk_label_set_text(GTK_LABEL(s->state), s->busy ? "Calcul en cours" :
                       (s->valid ? "À jour" : "À générer"));
    if (s->valid) style(s->state, "sc-ok");
    else gtk_widget_remove_css_class(s->state, "sc-ok");
}

static void sculta_dirty(gpointer sender, gpointer data) {
    (void)sender;
    ScultaPanel *s = data;
    if (!s->notice || s->busy || s->saving) return;
    s->valid = FALSE;
    gtk_picture_set_paintable(GTK_PICTURE(s->picture), NULL);
    gtk_widget_set_visible(s->placeholder, TRUE);
    sculta_note(s, "Générez un aperçu pour vérifier le modèle avant de l’ajouter.", FALSE);
    sculta_controls(s);
}

static char *sculta_text(ScultaPanel *s) {
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(s->source, &start, &end);
    return gtk_text_buffer_get_text(s->source, &start, &end, TRUE);
}

static void sculta_switch(GObject *sender, GParamSpec *spec, gpointer data) {
    (void)spec;
    ScultaPanel *s = data;
    guint which = gtk_drop_down_get_selected(GTK_DROP_DOWN(sender));
    if (which == s->selected || which >= s->drafts->len || s->busy || s->saving) return;
    if (s->selected < s->drafts->len) {
        char **old = (char **)&g_ptr_array_index(s->drafts, s->selected);
        g_free(*old);
        *old = sculta_text(s);
    }
    s->selected = which;
    gtk_text_buffer_set_text(s->source, g_ptr_array_index(s->drafts, which), -1);
    GtkTextIter start;
    gtk_text_buffer_get_start_iter(s->source, &start);
    gtk_text_buffer_place_cursor(s->source, &start);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(s->editor), &start, 0, TRUE, 0, 0);
}

static char *sculta_read_source(const char *path);

static GtkWidget *sculta_picker(ScultaPanel *s, const char *root) {
    // Limit automatic reads to the packaged examples. All other models
    // require an explicit file choice and a separate Generate action.
    static const char *samples[] = {"quai.sculta", "balise.sculta"};
    g_autoptr(GtkStringList) names = gtk_string_list_new(NULL);
    for (guint i = 0; i < G_N_ELEMENTS(samples); ++i) {
        g_autofree char *path = g_build_filename(root, "examples", samples[i], NULL);
        g_autofree char *text = sculta_read_source(path);
        if (!text || !*text) continue;
        gtk_string_list_append(names, samples[i]);
        g_ptr_array_add(s->drafts, g_steal_pointer(&text));
    }
    if (!s->drafts->len) {
        gtk_string_list_append(names, "plateforme.sculta");
        g_ptr_array_add(s->drafts, g_strdup(
            "socle = box(8, 6, 1, z0=0)\n"
            "    | color(0.22, 0.44, 0.92)\n"
            "pilier = cyl(1, 4, z0=1)\n"
            "    | color(0.87, 0.91, 1.0)\n"));
    }
    GtkWidget *picker = gtk_drop_down_new(G_LIST_MODEL(g_steal_pointer(&names)), NULL);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(picker), 0);
    gtk_widget_set_tooltip_text(picker, "Chaque exemple garde ses modifications pendant la session.");
    return picker;
}

static void sculta_done(GObject *child, GAsyncResult *res, gpointer data) {
    g_autoptr(GtkWindow) owner = GTK_WINDOW(data);
    ScultaPanel *s = g_object_get_data(G_OBJECT(owner), "sculta-panel");
    g_autofree char *out = NULL, *err = NULL;
    g_autoptr(GError) problem = NULL;
    gboolean received = g_subprocess_communicate_utf8_finish(G_SUBPROCESS(child), res, &out, &err, &problem);
    if (!gtk_window_get_child(owner)) return;
    s->busy = FALSE;
    if (!received || !g_subprocess_get_successful(G_SUBPROCESS(child))) {
        sculta_note(s, problem ? problem->message :
            (err && *err ? g_strstrip(err) : "La génération a échoué. Vérifiez le script."), TRUE);
    } else {
        g_autofree char *png = g_build_filename(s->folder, "preview.png", NULL);
        g_autofree char *rbxlx = g_build_filename(s->folder, "scene.rbxlx", NULL);
        g_autofree char *glb = g_build_filename(s->folder, "model.glb", NULL);
        g_autoptr(GdkTexture) texture = gdk_texture_new_from_filename(png, &problem);
        GStatBuf stat1, stat2;
        if (!texture || g_stat(rbxlx, &stat1) || g_stat(glb, &stat2) || !stat1.st_size || !stat2.st_size) {
            sculta_note(s, problem ? problem->message : "Le modèle ou la scène est incomplet. Relancez la génération.", TRUE);
        } else {
            gtk_picture_set_paintable(GTK_PICTURE(s->picture), GDK_PAINTABLE(texture));
            gtk_widget_set_visible(s->placeholder, FALSE);
            s->valid = TRUE;
            sculta_note(s, out && *out ? g_strstrip(out) : "Aperçu prêt. Vérifiez le placement dans la scène.", FALSE);
        }
    }
    if (!s->valid) sculta_cleanup(s);
    sculta_controls(s);
}

static void sculta_generate(GtkButton *button, gpointer data) {
    (void)button;
    ScultaPanel *s = data;
    if (s->busy || s->saving) return;
    g_autofree char *text = sculta_text(s);
    if (!text[0]) return;
    sculta_dirty(NULL, s);
    sculta_cleanup(s);
    if (strlen(text) > 262144) {
        sculta_note(s, "Script trop long. Limite de 256 Kio.", TRUE);
        return;
    }
    char values[4][G_ASCII_DTOSTR_BUF_SIZE];
    for (int i = 0; i < 4; ++i) {
        GtkSpinButton *spin = GTK_SPIN_BUTTON(s->numbers[i]);
        gtk_spin_button_update(spin);
        double value = gtk_spin_button_get_value(spin);
        if (!isfinite(value) || (i == 0 && value <= 0)) {
            sculta_note(s, "Vérifiez l’échelle et les coordonnées.", TRUE);
            return;
        }
        g_ascii_dtostr(values[i], sizeof values[i], value);
    }
    g_autoptr(GError) error = NULL;
    s->folder = g_dir_make_tmp("bloodstudio-sculta-XXXXXX", &error);
    if (!s->folder) {
        sculta_note(s, error->message, TRUE);
        return;
    }
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE);
    char *env[] = {"LANG=C.UTF-8", "PATH=/usr/bin:/bin", NULL};
    g_subprocess_launcher_set_environ(launcher, env);
    g_subprocess_launcher_set_cwd(launcher, s->folder);
    g_autoptr(GSubprocess) child = g_subprocess_launcher_spawn(launcher, &error,
        "/usr/bin/python3", "-I", "-B", s->bridge, "--out", s->folder, "--scale", values[0],
        "--x", values[1], "--y", values[2], "--z", values[3], NULL);
    if (!child) {
        sculta_note(s, error->message, TRUE);
        sculta_cleanup(s);
        return;
    }
    s->busy = TRUE;
    sculta_note(s, "Calcul du maillage et de l’aperçu…", FALSE);
    sculta_controls(s);
    g_subprocess_communicate_utf8_async(child, text, NULL, sculta_done, g_object_ref(s->window));
}

static void sculta_add(GtkButton *button, gpointer data) {
    (void)button;
    ScultaPanel *s = data;
    if (!s->valid || s->busy || s->saving || mode) return;
    g_autofree char *scene = g_build_filename(s->folder, "scene.rbxlx", NULL);
    if (!g_file_test(scene, G_FILE_TEST_IS_REGULAR)) {
        sculta_dirty(NULL, s);
        sculta_note(s, "La scène temporaire est indisponible. Relancez la génération.", TRUE);
        return;
    }
    // bs_path copies the path for the next event. Hide rather than destroy
    // the panel so the generated files remain alive until Blood reads them.
    bs_path(89, scene);
    gtk_widget_set_visible(GTK_WIDGET(s->window), FALSE);
}

static void sculta_saved(GObject *source, GAsyncResult *res, gpointer data) {
    g_autoptr(GtkWindow) owner = GTK_WINDOW(data);
    ScultaPanel *s = g_object_get_data(G_OBJECT(owner), "sculta-panel");
    g_autoptr(GError) problem = NULL;
    g_autoptr(GFile) file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(source), res, &problem);
    if (!gtk_window_get_child(owner)) return;
    s->saving = FALSE;
    sculta_controls(s);
    if (!file) {
        if (problem && !g_error_matches(problem, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED))
            sculta_note(s, problem->message, TRUE);
        return;
    }
    g_autofree char *path = g_file_get_path(file);
    const char *suffix = s->source_copy ? ".sculta" : ".glb";
    if (!path || !g_str_has_suffix(path, suffix)) {
        sculta_note(s, s->source_copy ? "Choisissez un fichier local avec l’extension .sculta."
                                      : "Choisissez un fichier local avec l’extension .glb.", TRUE);
        return;
    }
    g_autofree char *content = NULL;
    gsize length = 0;
    if (s->source_copy) {
        content = sculta_text(s);
        length = strlen(content);
    } else {
        g_autofree char *glb = g_build_filename(s->folder, "model.glb", NULL);
        if (!g_file_get_contents(glb, &content, &length, &problem)) {
            sculta_note(s, problem->message, TRUE);
            return;
        }
    }
    if (!bs_save_copy((const uint8_t *)path, strlen(path), (const uint8_t *)content, length)) {
        sculta_note(s, "Copie impossible. Choisissez un nouveau nom dans un dossier accessible.", TRUE);
        return;
    }
    g_autofree char *display_name = g_filename_display_basename(path);
    g_autofree char *success = g_strdup_printf(s->source_copy ?
        "Script enregistré dans %s." : "Copie exacte enregistrée dans %s.", display_name);
    sculta_note(s, success, FALSE);
}

static void sculta_save(GtkButton *button, gpointer data) {
    ScultaPanel *s = data;
    if (s->busy || s->saving) return;
    s->source_copy = GTK_WIDGET(button) == s->save_source;
    if (s->source_copy ? !gtk_text_buffer_get_char_count(s->source) : !s->valid) return;
    s->saving = TRUE;
    sculta_controls(s);
    g_autoptr(GtkFileDialog) dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, s->source_copy ? "Enregistrer une copie du script"
                                                    : "Enregistrer une copie du maillage");
    gtk_file_dialog_set_initial_name(dialog, s->source_copy ? "Modele.sculta" : "Modele.glb");
    gtk_file_dialog_set_modal(dialog, TRUE);
    gtk_file_dialog_save(dialog, s->window, NULL, sculta_saved, g_object_ref(s->window));
}

// Local source only. The bounded read also covers a file growing after stat.
static char *sculta_read_source(const char *path) {
    enum { LIMIT = 256 * 1024 };
    if (!path || !g_str_has_suffix(path, ".sculta") ||
        g_file_test(path, G_FILE_TEST_IS_SYMLINK) || !g_file_test(path, G_FILE_TEST_IS_REGULAR)) return NULL;
    int flags = O_RDONLY | O_NONBLOCK;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
    int fd = g_open(path, flags, 0);
    if (fd < 0) return NULL;
    struct stat st;
    gsize used = 0;
    g_autofree char *text = g_malloc(LIMIT + 1);
    gboolean ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size <= LIMIT;
    while (ok && used < LIMIT + 1) {
        ssize_t got = read(fd, text + used, LIMIT + 1 - used);
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) { ok = FALSE; break; }
        if (!got) break;
        used += (gsize)got;
    }
    close(fd);
    if (!ok || used > LIMIT || !g_utf8_validate(text, used, NULL)) return NULL;
    text[used] = 0;
    return g_steal_pointer(&text);
}

static void sculta_loaded(GObject *source, GAsyncResult *res, gpointer data) {
    g_autoptr(GtkWindow) owner = GTK_WINDOW(data);
    ScultaPanel *s = g_object_get_data(G_OBJECT(owner), "sculta-panel");
    g_autoptr(GError) problem = NULL;
    g_autoptr(GFile) file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(source), res, &problem);
    if (!gtk_window_get_child(owner)) return;
    s->saving = FALSE;
    sculta_controls(s);
    if (!file) {
        if (problem && !g_error_matches(problem, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED))
            sculta_note(s, problem->message, TRUE);
        return;
    }
    g_autofree char *path = g_file_get_path(file);
    g_autofree char *text = sculta_read_source(path);
    if (!text) {
        sculta_note(s, "Choisissez un fichier .sculta local en UTF-8 de 256 Kio maximum.", TRUE);
        return;
    }
    // Never replace a draft, even when two files have the same basename.
    g_autofree char *base = g_filename_display_basename(path);
    g_autofree char *entry = g_strdup_printf("%s · %u", base, s->drafts->len + 1);
    GtkStringList *names = GTK_STRING_LIST(gtk_drop_down_get_model(GTK_DROP_DOWN(s->picker)));
    g_ptr_array_add(s->drafts, g_steal_pointer(&text));
    gtk_string_list_append(names, entry);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(s->picker), s->drafts->len - 1);
    gtk_widget_grab_focus(s->editor);
    sculta_note(s, "Script chargé. Vérifiez le code, puis cliquez sur Générer.", FALSE);
}

static void sculta_load(GtkButton *button, gpointer data) {
    (void)button;
    ScultaPanel *s = data;
    if (s->busy || s->saving) return;
    s->saving = TRUE;
    sculta_controls(s);
    g_autoptr(GtkFileDialog) dialog = gtk_file_dialog_new();
    g_autoptr(GtkFileFilter) filter_source = gtk_file_filter_new();
    gtk_file_filter_set_name(filter_source, "Scripts Sculta (*.sculta)");
    gtk_file_filter_add_pattern(filter_source, "*.sculta");
    gtk_file_dialog_set_default_filter(dialog, filter_source);
    gtk_file_dialog_set_title(dialog, "Ouvrir un script Sculta");
    gtk_file_dialog_set_modal(dialog, TRUE);
    gtk_file_dialog_open(dialog, s->window, NULL, sculta_loaded, g_object_ref(s->window));
}

static gboolean sculta_key(GtkEventControllerKey *keys_in, guint key, guint code,
                           GdkModifierType modifiers, gpointer data) {
    (void)keys_in;
    (void)code;
    ScultaPanel *s = data;
    if (!(modifiers & GDK_CONTROL_MASK)) return FALSE;
    if (key == GDK_KEY_Return || key == GDK_KEY_KP_Enter) {
        sculta_generate(NULL, s);
        return TRUE;
    }
    if (gdk_keyval_to_lower(key) == GDK_KEY_o) {
        sculta_load(NULL, s);
        return TRUE;
    }
    if (gdk_keyval_to_lower(key) == GDK_KEY_s) {
        sculta_save(GTK_BUTTON((modifiers & GDK_SHIFT_MASK) ? s->save : s->save_source), s);
        return TRUE;
    }
    return FALSE;
}

static GtkWidget *sculta_button(const char *caption, const char *tip, GCallback action, ScultaPanel *s) {
    GtkWidget *button = style(gtk_button_new_with_label(caption), "sc-btn");
    gtk_widget_set_tooltip_text(button, tip);
    g_signal_connect(button, "clicked", action, s);
    return button;
}

static GtkWidget *sculta_number(ScultaPanel *s, int i, const char *name) {
    GtkWidget *column = wide(box(TRUE, 5));
    GtkWidget *caption = label(name, "sc-sub");
    GtkWidget *spin = gtk_spin_button_new_with_range(i ? -1000000 : 0.001, i ? 1000000 : 10000, i ? 1 : 0.1);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(spin), 3);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), i ? 0 : 1);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(spin), TRUE);
    gtk_editable_set_width_chars(GTK_EDITABLE(spin), 7);
    gtk_label_set_mnemonic_widget(GTK_LABEL(caption), spin);
    g_signal_connect(spin, "changed", G_CALLBACK(sculta_dirty), s);
    g_signal_connect(spin, "value-changed", G_CALLBACK(sculta_dirty), s);
    s->numbers[i] = spin;
    append(column, caption);
    append(column, spin);
    return column;
}

static GtkWidget *sculta_source(ScultaPanel *s) {
    GtkWidget *left = style(box(TRUE, 0), "sc-panel");
    GtkWidget *head = style(box(FALSE, 10), "sc-panel-head");
    append(head, wide(label("Sculta-Pipe · Blood", "sc-caption")));
    s->load_source = style(gtk_button_new_with_label("Ouvrir…"), "sc-minor");
    s->save_source = style(gtk_button_new_with_label("Enregistrer…"), "sc-minor");
    gtk_widget_set_tooltip_text(s->load_source, "Charger un script .sculta  ·  Ctrl + O");
    gtk_widget_set_tooltip_text(s->save_source, "Enregistrer une copie du script .sculta  ·  Ctrl + S");
    g_signal_connect(s->load_source, "clicked", G_CALLBACK(sculta_load), s);
    g_signal_connect(s->save_source, "clicked", G_CALLBACK(sculta_save), s);
    append(head, s->load_source);
    append(head, s->save_source);
    append(left, head);
    GtkSourceBuffer *source = gtk_source_buffer_new(NULL);
    GtkSourceStyleScheme *scheme = gtk_source_style_scheme_manager_get_scheme(
        gtk_source_style_scheme_manager_get_default(), "Adwaita-dark");
    if (scheme) gtk_source_buffer_set_style_scheme(source, scheme);
    // Sculta-Pipe uses Python-style strings, number literals and # comments.
    GtkSourceLanguage *lex = gtk_source_language_manager_get_language(
        gtk_source_language_manager_get_default(), "python3");
    if (lex) gtk_source_buffer_set_language(source, lex);
    s->source = GTK_TEXT_BUFFER(source);
    s->editor = style(gtk_source_view_new_with_buffer(source), "sc-code");
    g_object_unref(source);
    gtk_source_view_set_show_line_numbers(GTK_SOURCE_VIEW(s->editor), TRUE);
    gtk_source_view_set_auto_indent(GTK_SOURCE_VIEW(s->editor), TRUE);
    gtk_source_view_set_insert_spaces_instead_of_tabs(GTK_SOURCE_VIEW(s->editor), TRUE);
    gtk_source_view_set_tab_width(GTK_SOURCE_VIEW(s->editor), 4);
    gtk_source_view_set_highlight_current_line(GTK_SOURCE_VIEW(s->editor), TRUE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(s->editor), TRUE);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(s->editor), 12);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(s->editor), 10);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(s->editor), 12);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(s->editor), GTK_WRAP_WORD_CHAR);
    GtkWidget *scroller = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller), s->editor);
    gtk_widget_set_vexpand(scroller, TRUE);
    append(left, scroller);
    return left;
}

static GtkWidget *sculta_preview(ScultaPanel *s) {
    GtkWidget *right = style(box(TRUE, 0), "sc-panel");
    GtkWidget *head = style(box(FALSE, 10), "sc-panel-head");
    append(head, wide(label("Aperçu 3D", "sc-heading")));
    s->state = label("À générer", "sc-state");
    append(head, s->state);
    append(right, head);
    GtkWidget *stage = style(gtk_overlay_new(), "sc-stage");
    gtk_widget_set_vexpand(stage, TRUE);
    s->picture = gtk_picture_new();
    gtk_picture_set_can_shrink(GTK_PICTURE(s->picture), TRUE);
    gtk_picture_set_content_fit(GTK_PICTURE(s->picture), GTK_CONTENT_FIT_CONTAIN);
    gtk_picture_set_alternative_text(GTK_PICTURE(s->picture), "Aperçu du maillage Sculta");
    gtk_overlay_set_child(GTK_OVERLAY(stage), s->picture);
    s->placeholder = box(TRUE, 10);
    gtk_widget_set_halign(s->placeholder, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(s->placeholder, GTK_ALIGN_CENTER);
    GtkWidget *icon = gtk_image_new_from_icon_name("applications-graphics-symbolic");
    gtk_image_set_pixel_size(GTK_IMAGE(icon), 34);
    append(s->placeholder, style(icon, "sc-sub"));
    append(s->placeholder, label("Générer avec Ctrl + Entrée", "sc-sub"));
    gtk_overlay_add_overlay(GTK_OVERLAY(stage), s->placeholder);
    append(right, stage);
    return right;
}

static void open_sculta(void) {
    if (sculta_window) {
        ScultaPanel *s = g_object_get_data(G_OBJECT(sculta_window), "sculta-panel");
        sculta_controls(s);
        gtk_window_present(sculta_window);
        return;
    }
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return;
    g_autofree char *bin = g_path_get_dirname(exe);
    g_autofree char *root = g_path_get_dirname(bin);
    ScultaPanel *s = g_new0(ScultaPanel, 1);
    s->bridge = g_build_filename(root, "bridge", "generate.py", NULL);
    s->drafts = g_ptr_array_new_with_free_func(g_free);
    s->selected = GTK_INVALID_LIST_POSITION;
    s->window = sculta_window = GTK_WINDOW(gtk_window_new());
    g_object_add_weak_pointer(G_OBJECT(s->window), (gpointer *)&sculta_window);
    g_object_set_data_full(G_OBJECT(s->window), "sculta-panel", s, sculta_free);
    gtk_window_set_transient_for(s->window, win);
    gtk_window_set_destroy_with_parent(s->window, TRUE);
    gtk_window_set_hide_on_close(s->window, TRUE);
    gtk_window_set_modal(s->window, TRUE);
    gtk_window_set_title(s->window, "Sculta · BloodStudio");
    gtk_window_set_default_size(s->window, 1000, 680);
    style(GTK_WIDGET(s->window), "sculta-window");

    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
#if GTK_CHECK_VERSION(4,12,0)
    gtk_css_provider_load_from_string(css, sculta_css);
#else
    gtk_css_provider_load_from_data(css, sculta_css, -1);
#endif
    gtk_style_context_add_provider_for_display(gtk_widget_get_display(GTK_WIDGET(win)),
        GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    GtkWidget *body = box(TRUE, 0);
    gtk_window_set_child(s->window, body);
    GtkWidget *content = box(TRUE, 14);
    gtk_widget_set_margin_start(content, 18);
    gtk_widget_set_margin_end(content, 18);
    gtk_widget_set_margin_top(content, 16);
    gtk_widget_set_margin_bottom(content, 16);
    append(body, content);
    GtkWidget *header = box(FALSE, 12);
    append(header, wide(label("Sculta", "sc-title")));
    append(header, label("Script", "sc-sub"));
    s->picker = sculta_picker(s, root);
    append(header, s->picker);
    s->generate = sculta_button("Générer", "Calculer le modèle et son aperçu  ·  Ctrl + Entrée",
                                G_CALLBACK(sculta_generate), s);
    style(s->generate, "sc-primary");
    append(header, s->generate);
    append(content, header);

    GtkWidget *panels = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_vexpand(panels, TRUE);
    gtk_paned_set_start_child(GTK_PANED(panels), sculta_source(s));
    gtk_paned_set_end_child(GTK_PANED(panels), sculta_preview(s));
    gtk_paned_set_position(GTK_PANED(panels), 440);
    gtk_widget_set_size_request(panels, -1, 190);
    append(content, panels);
    append(content, label("Placement dans Roblox", "sc-heading"));
    s->placement = box(FALSE, 12);
    gtk_box_set_homogeneous(GTK_BOX(s->placement), TRUE);
    append(s->placement, sculta_number(s, 0, "Studs par unité"));
    append(s->placement, sculta_number(s, 1, "Décalage X"));
    append(s->placement, sculta_number(s, 2, "Décalage Y"));
    append(s->placement, sculta_number(s, 3, "Décalage Z"));
    append(content, s->placement);
    append(content, label("Les formes courbes sont approchées par des blocs dans la scène. Le GLB conserve le maillage exact.", "sc-sub"));

    GtkWidget *footer = style(box(FALSE, 10), "sc-footer");
    s->spinner = gtk_spinner_new();
    append(footer, s->spinner);
    s->notice = label("", "sc-sub");
    gtk_label_set_wrap(GTK_LABEL(s->notice), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(s->notice), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_selectable(GTK_LABEL(s->notice), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(s->notice), 36);
    GtkWidget *messages = wide(scroll(s->notice, FALSE));
    gtk_widget_set_vexpand(messages, FALSE);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(messages), 44);
    append(footer, messages);
    s->save = sculta_button("Enregistrer le GLB…", "Créer une copie exacte du maillage  ·  Ctrl + Maj + S",
                            G_CALLBACK(sculta_save), s);
    s->insert = sculta_button("Ajouter à la scène", "Insérer le modèle dans la scène active",
                              G_CALLBACK(sculta_add), s);
    style(s->insert, "sc-primary");
    append(footer, s->save);
    append(footer, s->insert);
    append(body, footer);
    GtkEventController *keys_in = gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(keys_in, GTK_PHASE_CAPTURE);
    g_signal_connect(keys_in, "key-pressed", G_CALLBACK(sculta_key), s);
    gtk_widget_add_controller(GTK_WIDGET(s->window), keys_in);
    g_signal_connect(s->source, "changed", G_CALLBACK(sculta_dirty), s);
    g_signal_connect(s->picker, "notify::selected", G_CALLBACK(sculta_switch), s);
    sculta_switch(G_OBJECT(s->picker), NULL, s);
    sculta_controls(s);
    gtk_window_present(s->window);
    gtk_widget_grab_focus(s->editor);
}
