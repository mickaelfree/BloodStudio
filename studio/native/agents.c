// SPDX-License-Identifier: GPL-3.0-only
// Prepare a local MCP client snippet. Never start, configure or contact a client.
#include <gtk/gtk.h>
#include <jansson.h>
#include <string.h>

extern void bs_path(int32_t event, const char *path);

typedef struct {
    GtkWindow *window;
    GtkWidget *inputs, *path, *id, *create, *copy, *build, *inspect, *status, *text;
    char *project, *entry, *sample, *config, *workspace;
} Agents;

static void agents_free(gpointer ptr) {
    Agents *a = ptr;
    g_free(a->project);
    g_free(a->entry);
    g_free(a->sample);
    g_free(a->workspace);
    g_free(a->config);
    g_free(a);
}

static void agents_status(Agents *a, const char *text) {
    gtk_label_set_text(GTK_LABEL(a->status), text);
}

static void agents_reset(GtkEditable *entry, gpointer data) {
    (void)entry;
    Agents *a = data;
    g_clear_pointer(&a->config, g_free);
    g_clear_pointer(&a->workspace, g_free);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text)), "", -1);
    gtk_widget_set_sensitive(a->copy, FALSE);
    gtk_widget_set_sensitive(a->build, FALSE);
    gtk_widget_set_sensitive(a->inspect, FALSE);
    const char *id = gtk_editable_get_text(GTK_EDITABLE(a->id));
    gboolean valid = g_regex_match_simple("^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$", id, 0, 0);
    gtk_widget_set_sensitive(a->create, a->project && valid);
    agents_status(a, !a->project ? "Choose a local Rojo project or the Jump Lab example." :
                  !valid ? "Use a letter or digit first, followed by letters, digits, _ or -." :
                  "A sibling copy and a local workspace registry will be created.");
}

static void agents_project(Agents *a, const char *path) {
    if (!path || !g_path_is_absolute(path) || !g_str_has_suffix(path, ".project.json") ||
        !g_utf8_validate(path, -1, NULL) || !g_file_test(path, G_FILE_TEST_IS_REGULAR)) {
        g_clear_pointer(&a->project, g_free);
        gtk_label_set_text(GTK_LABEL(a->path), "No project selected");
        gtk_widget_set_tooltip_text(a->path, NULL);
        agents_reset(NULL, a);
        agents_status(a, "Choose an existing local .project.json file.");
        return;
    }
    g_free(a->project);
    a->project = g_strdup(path);
    gtk_label_set_text(GTK_LABEL(a->path), path);
    gtk_widget_set_tooltip_text(a->path, path);
    agents_reset(NULL, a);
}

static void agents_selected(GObject *source, GAsyncResult *result, gpointer data) {
    g_autoptr(GtkWindow) win = GTK_WINDOW(data);
    g_autoptr(GFile) file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(source), result, NULL);
    if (!file || !gtk_window_get_child(win)) return;
    g_autofree char *path = g_file_get_path(file);
    agents_project(g_object_get_data(G_OBJECT(win), "agents"), path);
}

static void agents_choose(GtkButton *button, gpointer data) {
    (void)button;
    Agents *a = data;
    g_autoptr(GtkFileDialog) dialog = gtk_file_dialog_new();
    g_autoptr(GtkFileFilter) filter = gtk_file_filter_new();
    g_autoptr(GListStore) filters = g_list_store_new(GTK_TYPE_FILE_FILTER);
    gtk_file_filter_add_pattern(filter, "*.project.json");
    gtk_file_filter_set_name(filter, "Rojo project");
    g_list_store_append(filters, filter);
    gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filters));
    gtk_file_dialog_open(dialog, a->window, NULL, agents_selected, g_object_ref(a->window));
}

static void agents_example(GtkButton *button, gpointer data) {
    (void)button;
    Agents *a = data;
    agents_project(a, a->sample);
}

static void agents_copy(GtkButton *button, gpointer data) {
    (void)button;
    Agents *a = data;
    if (!a->config) return;
    gdk_clipboard_set_text(gtk_widget_get_clipboard(a->copy), a->config);
    agents_status(a, "Copied local JSON. Paste it into your MCP client to connect.");
}

// Runs on a worker with immutable inputs. No shell, mcp, ui or project-root build.
static char *agents_call(Agents *a, const char *id, const char *command, GError **error) {
    const char *fork_args[] = {"node", a->entry, "fork", id, "--project", a->project, NULL};
    const char *scoped[] = {"node", a->entry, command, "--project", a->project, "--workspace", id, NULL};
    const char **argv = !strcmp(command, "fork") ? fork_args : scoped;
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE);
    g_subprocess_launcher_unsetenv(launcher, "NODE_OPTIONS");
    g_subprocess_launcher_unsetenv(launcher, "NODE_PATH");
    g_autoptr(GSubprocess) child = g_subprocess_launcher_spawnv(launcher, argv, error);
    if (!child) return NULL;
    g_autofree char *out = NULL, *err = NULL;
    if (!g_subprocess_communicate_utf8(child, NULL, NULL, &out, &err, error)) return NULL;
    if (!g_subprocess_get_successful(child)) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, err && *err ? err : "Node command failed.");
        return NULL;
    }
    return g_steal_pointer(&out);
}

static gboolean scoped_config(const char *text, const char *id) {
    json_t *doc = json_loads(text, JSON_REJECT_DUPLICATES, NULL);
    json_t *servers = json_object_get(doc, "mcpServers");
    json_t *client = json_object_get(servers, "bloodstudio");
    json_t *args = json_object_get(client, "args");
    size_t n = json_array_size(args);
    gboolean valid = json_object_size(servers) == 1 && n == 8 &&
        !g_strcmp0(json_string_value(json_array_get(args, 1)), "mcp") &&
        !g_strcmp0(json_string_value(json_array_get(args, 2)), "--project") &&
        !g_strcmp0(json_string_value(json_array_get(args, 4)), "--manifest") &&
        !g_strcmp0(json_string_value(json_array_get(args, n - 2)), "--workspace") &&
        !g_strcmp0(json_string_value(json_array_get(args, n - 1)), id);
    json_decref(doc);
    return valid;
}

static void agents_work(GTask *task, gpointer source, gpointer data, GCancellable *cancel) {
    (void)cancel;
    Agents *a = g_object_get_data(G_OBJECT(source), "agents");
    const char *id = data;
    GError *error = NULL;
    if (a->config) {
        g_autofree char *built = agents_call(a, id, "build", &error);
        if (!built) { g_task_return_error(task, error); return; }
        g_task_return_pointer(task, g_build_filename(a->workspace, "build", "BloodStudio.rbxl", NULL), g_free);
        return;
    }
    g_autofree char *forked = agents_call(a, id, "fork", &error);
    if (!forked) { g_task_return_error(task, error); return; }
    json_t *doc = json_loads(forked, JSON_REJECT_DUPLICATES, NULL);
    const char *path = json_string_value(json_object_get(doc, "root"));
    if (path && g_path_is_absolute(path) && !g_strcmp0(json_string_value(json_object_get(doc, "id")), id))
        a->workspace = g_strdup(path);
    json_decref(doc);
    if (!a->workspace) {
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "Copy could not be verified.");
        return;
    }
    char *config = agents_call(a, id, "config", &error);
    if (!config) { g_task_return_error(task, error); return; }
    if (!scoped_config(config, id)) {
        g_free(config);
        g_task_return_new_error(task, G_IO_ERROR, G_IO_ERROR_FAILED, "Missing workspace scope.");
        return;
    }
    g_task_return_pointer(task, config, g_free);
}

static void agents_done(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    Agents *a = g_object_get_data(source, "agents");
    g_autoptr(GError) error = NULL;
    g_autofree char *value = g_task_propagate_pointer(G_TASK(result), &error);
    if (!gtk_window_get_child(a->window) || !gtk_widget_get_visible(GTK_WIDGET(a->window))) return;
    gtk_window_set_deletable(a->window, TRUE);
    gtk_widget_set_sensitive(a->inputs, TRUE);
    if (error) {
        agents_status(a, error->message);
    } else if (a->config) {
        agents_status(a, value);
        gtk_widget_set_sensitive(a->inspect, TRUE);
    } else {
        a->config = g_steal_pointer(&value);
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text)), a->config, -1);
        gtk_widget_set_sensitive(a->create, FALSE);
        gtk_widget_set_sensitive(a->copy, TRUE);
        agents_status(a, "Only the isolated copy is writable through this configuration.");
    }
    gtk_widget_set_sensitive(a->build, a->config != NULL);
}

static void agents_run(GtkButton *button, gpointer data) {
    Agents *a = data;
    if (!gtk_widget_is_sensitive(GTK_WIDGET(button))) return;
    gtk_widget_set_sensitive(a->inputs, FALSE);
    gtk_widget_set_sensitive(a->build, FALSE);
    gtk_widget_set_sensitive(a->inspect, FALSE);
    gtk_window_set_deletable(a->window, FALSE);
    agents_status(a, a->config ? "Building the copy with Rojo…" : "Preparing the local copy…");
    g_autoptr(GTask) task = g_task_new(a->window, NULL, agents_done, NULL);
    g_task_set_task_data(task, g_strdup(gtk_editable_get_text(GTK_EDITABLE(a->id))), g_free);
    g_task_run_in_thread(task, agents_work);
}

static void agents_inspect(GtkButton *button, gpointer data) {
    Agents *a = data;
    if (!a->config || !a->workspace || !gtk_widget_is_sensitive(GTK_WIDGET(button))) return;
    g_autofree char *path = g_build_filename(a->workspace, "build", "BloodStudio.rbxl", NULL);
    bs_path(40, path);
    gtk_window_close(a->window);
}

static GtkWidget *agents_button(GtkWidget *box, const char *name, GCallback cb, Agents *a) {
    GtkWidget *w = gtk_button_new_with_label(name);
    gtk_box_append(GTK_BOX(box), w);
    g_signal_connect(w, "clicked", cb, a);
    return w;
}

void bs_agents(GtkWindow *win) {
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return;
    g_autofree char *bin = g_path_get_dirname(exe);
    g_autofree char *root = g_path_get_dirname(bin);
    Agents *a = g_new0(Agents, 1);
    a->entry = g_build_filename(root, "agents", "bloodstudio.mjs", NULL);
    a->sample = g_build_filename(root, "examples", "JumpLab", "JumpLab.project.json", NULL);
    a->window = GTK_WINDOW(gtk_window_new());
    g_object_set_data_full(G_OBJECT(a->window), "agents", a, agents_free);
    gtk_window_set_transient_for(a->window, win);
    gtk_window_set_destroy_with_parent(a->window, TRUE);
    gtk_window_set_modal(a->window, TRUE);
    gtk_window_set_title(a->window, "BloodStudio  /  MCP");
    gtk_window_set_default_size(a->window, 670, 490);
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start(body, 18);
    gtk_widget_set_margin_end(body, 18);
    gtk_widget_set_margin_top(body, 18);
    gtk_widget_set_margin_bottom(body, 18);
    gtk_window_set_child(a->window, body);
    GtkWidget *head = gtk_label_new("Local Rojo project    /    MCP over stdio");
    gtk_widget_add_css_class(head, "title-3");
    gtk_label_set_xalign(GTK_LABEL(head), 0);
    gtk_box_append(GTK_BOX(body), head);
    a->inputs = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_append(GTK_BOX(body), a->inputs);
    GtkWidget *pick = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(a->inputs), pick);
    agents_button(pick, "Choose .project.json…", G_CALLBACK(agents_choose), a);
    agents_button(pick, "Jump Lab", G_CALLBACK(agents_example), a);
    a->path = gtk_label_new("No project selected");
    gtk_label_set_ellipsize(GTK_LABEL(a->path), PANGO_ELLIPSIZE_MIDDLE);
    gtk_box_append(GTK_BOX(pick), a->path);
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(a->inputs), line);
    a->id = gtk_entry_new();
    gtk_widget_set_hexpand(a->id, TRUE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(a->id), "New workspace ID");
    gtk_entry_set_max_length(GTK_ENTRY(a->id), 48);
    gtk_box_append(GTK_BOX(line), a->id);
    a->create = agents_button(line, "Create isolated copy", G_CALLBACK(agents_run), a);
    gtk_widget_add_css_class(a->create, "suggested-action");
    a->status = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(a->status), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(a->status), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(a->status), 76);
    gtk_label_set_selectable(GTK_LABEL(a->status), TRUE);
    gtk_label_set_xalign(GTK_LABEL(a->status), 0);
    gtk_box_append(GTK_BOX(body), a->status);
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_box_append(GTK_BOX(body), scroll);
    a->text = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(a->text), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(a->text), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(a->text), GTK_WRAP_CHAR);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), a->text);
    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(body), actions);
    a->copy = agents_button(actions, "Copy MCP JSON", G_CALLBACK(agents_copy), a);
    a->build = agents_button(actions, "Build copy (.rbxl)", G_CALLBACK(agents_run), a);
    a->inspect = agents_button(actions, "Inspect build", G_CALLBACK(agents_inspect), a);
    g_signal_connect(a->id, "changed", G_CALLBACK(agents_reset), a);
    agents_reset(NULL, a);
    gtk_window_present(a->window);
}
