// SPDX-License-Identifier: GPL-3.0-only
// Prepare a local MCP client snippet or review two registered Rojo copies.
// No agent starts here. Neither workflow builds or edits the original project.
#include <gtk/gtk.h>
#include <jansson.h>
#include <string.h>

extern void bs_path(int32_t event, const char *path);

extern void bs_missions(GtkWidget *box);

typedef struct {
    GtkWindow *window;
    GtkWidget *inputs, *path, *id, *create, *copy, *build, *inspect, *status, *text;
    GtkWidget *preview, *load, *side[2], *compare, *build_side[2], *actions;
    char *project, *entry, *sample, *config, *workspace, *revision;
    gboolean changing;
} Agents;

static void agents_free(gpointer ptr) {
    Agents *a = ptr;
    g_free(a->project);
    g_free(a->entry);
    g_free(a->sample);
    g_free(a->workspace);
    g_free(a->config);
    g_free(a->revision);
    g_free(a);
}

static void agents_status(Agents *a, const char *text) {
    gtk_label_set_text(GTK_LABEL(a->status), text);
}

static const char *selected_id(Agents *a, int i) {
    gpointer item = gtk_drop_down_get_selected_item(GTK_DROP_DOWN(a->side[i]));
    return item ? gtk_string_object_get_string(GTK_STRING_OBJECT(item)) : NULL;
}

static void agents_clear(Agents *a) {
    g_clear_pointer(&a->config, g_free);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(a->preview), FALSE);
    gtk_widget_set_sensitive(a->preview, FALSE);
    g_clear_pointer(&a->workspace, g_free);
    g_clear_pointer(&a->revision, g_free);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text)), "", -1);
    gtk_widget_set_sensitive(a->copy, FALSE);
    gtk_widget_set_sensitive(a->build, FALSE);
    gtk_widget_set_sensitive(a->inspect, FALSE);
    for (int i = 0; i < 2; ++i) gtk_widget_set_sensitive(a->build_side[i], FALSE);
    const char *left = selected_id(a, 0), *right = selected_id(a, 1);
    gtk_widget_set_sensitive(a->compare, left && right && g_ascii_strcasecmp(left, right));
    gtk_widget_set_sensitive(a->load, a->project != NULL);
}

static void agents_reset(GtkEditable *entry, gpointer data) {
    Agents *a = data;
    if (!entry) {
        a->changing = TRUE;
        for (int i = 0; i < 2; ++i) {
            gtk_drop_down_set_model(GTK_DROP_DOWN(a->side[i]), NULL);
            gtk_widget_set_sensitive(a->side[i], FALSE);
        }
        a->changing = FALSE;
    }
    agents_clear(a);
    const char *id = gtk_editable_get_text(GTK_EDITABLE(a->id));
    gboolean valid = g_regex_match_simple("^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$", id, 0, 0);
    gtk_widget_set_sensitive(a->create, a->project && valid);
    agents_status(a, !a->project ? "Choose a local Rojo project or the Jump Lab example." :
                  !*id ? "Create an isolated copy or load existing copies to compare." :
                  !valid ? "Use a letter or digit first, followed by letters, digits, _ or -." :
                  "A sibling copy and a local workspace registry will be created.");
}

static void agents_changed(GObject *source, GParamSpec *param, gpointer data) {
    (void)source;
    (void)param;
    Agents *a = data;
    if (a->changing) return;
    agents_clear(a);
    agents_status(a, gtk_widget_get_sensitive(a->compare)
        ? "Compare both copies against the current project. No merge is performed."
        : "Select two different copies.");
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

// The main thread owns the widgets. The worker receives a frozen request and
// only writes to its result fields. No shell, mcp, ui or project-root build.
typedef enum { NEW_COPY, BUILD_COPY, LOAD_LIST, COMPARE, BUILD_A, BUILD_B } Operation;
typedef struct {
    Operation op;
    char *entry, *project, *id, *left, *right, *revision, *workspace, *text;
    json_t *list;
    json_int_t changes, conflicts;
} AgentJob;

static void job_free(gpointer data) {
    AgentJob *job = data;
    g_free(job->entry);
    g_free(job->project);
    g_free(job->id);
    g_free(job->left);
    g_free(job->right);
    g_free(job->revision);
    g_free(job->workspace);
    g_free(job->text);
    json_decref(job->list);
    g_free(job);
}

static char *agents_call(AgentJob *job, const char *command, GError **error) {
    const char *fork_args[] = {"node", job->entry, "fork", job->id, "--project", job->project, NULL};
    const char *scoped[] = {"node", job->entry, command, "--project", job->project, "--workspace", job->id, NULL};
    const char *list[] = {"node", job->entry, "workspaces", "--project", job->project, NULL};
    g_autofree char *dir = g_path_get_dirname(job->entry);
    g_autofree char *helper = g_build_filename(dir, "compare.mjs", NULL);
    const char *compare[] = {"node", helper, job->project, job->left, job->right, NULL};
    const char **argv = !strcmp(command, "fork") ? fork_args : !strcmp(command, "workspaces") ? list :
                        !strcmp(command, "compare") ? compare : scoped;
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

// Grant preview access only for the copy just created. No program is
// launched here. An existing MCP process retains its original permissions.
static void agents_preview(GtkCheckButton *button, gpointer data) {
    Agents *a=data;
    if (!a->config || !a->workspace) return;
    gboolean enable=gtk_check_button_get_active(button);
    json_t *doc=json_loads(a->config, JSON_REJECT_DUPLICATES, NULL);
    json_t *servers=json_object_get(doc, "mcpServers");
    json_t *args=json_object_get(json_object_get(servers, "bloodstudio"), "args");
    const char *id=gtk_editable_get_text(GTK_EDITABLE(a->id));
    gboolean ok=FALSE;
    if (enable && scoped_config(a->config, id))
        ok=json_array_append_new(args,json_string("--photo-preview"))==0;
    if (!enable && json_array_size(args)==9 &&
        !g_strcmp0(json_string_value(json_array_get(args,8)), "--photo-preview"))
        ok=json_array_remove(args,8)==0;
    char *next=ok ? json_dumps(doc,JSON_INDENT(2)) : NULL;
    json_decref(doc);
    if (!next || (!enable && !scoped_config(next,id))) {
        free(next);
        agents_clear(a);
        agents_status(a,"Could not verify the selected MCP copy.");
        return;
    }
    g_free(a->config);
    a->config=g_strdup(next);
    free(next);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text)),a->config,-1);
    agents_status(a, enable ? "This client can request reduced images from this copy. Copy the new JSON before connecting."
                            : "Metadata only. Replace the client JSON and restart any existing session.");
}

static gboolean review_pair(AgentJob *job, GError **error) {
    g_autofree char *value = agents_call(job, "compare", error);
    if (!value) return FALSE;
    json_t *doc = json_loads(value, JSON_REJECT_DUPLICATES, NULL);
    const char *left, *right, *revision, *report;
    gboolean valid = !json_unpack(doc, "{s:s,s:s,s:s,s:s,s:I,s:I}",
        "left", &left, "right", &right, "revision", &revision, "report", &report,
        "changes", &job->changes, "conflicts", &job->conflicts) &&
        !strcmp(left, job->left) && !strcmp(right, job->right) &&
        strlen(revision) == 64 && strspn(revision, "0123456789abcdef") == 64 &&
        *report && strlen(report) <= 65536 && job->conflicts >= 0 && job->conflicts <= job->changes;
    if (!valid) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Invalid comparison result.");
    } else if (job->op == COMPARE) {
        job->revision = g_strdup(revision);
        job->text = g_strdup(report);
    } else if (g_strcmp0(job->revision, revision)) {
        valid = FALSE;
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED,
                            "Inputs changed. Compare again before inspecting a build.");
    }
    json_decref(doc);
    return valid;
}

static gboolean perform_job(AgentJob *job, GError **error) {
    if (job->op == LOAD_LIST) {
        g_autofree char *value = agents_call(job, "workspaces", error);
        if (!value) return FALSE;
        json_t *doc = json_loads(value, JSON_REJECT_DUPLICATES, NULL);
        job->list = json_incref(json_object_get(doc, "workspaces"));
        json_decref(doc);
        gboolean valid = json_is_array(job->list);
        size_t i;
        json_t *item;
        json_array_foreach(job->list, i, item) {
            if (!json_is_string(item) || !g_regex_match_simple("^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$",
                    json_string_value(item), 0, 0)) { valid = FALSE; break; }
        }
        if (!valid) g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Invalid workspace list.");
        return valid;
    }
    if (job->op == COMPARE) return review_pair(job, error);
    if (job->op != NEW_COPY) {
        gboolean reviewed = job->op == BUILD_A || job->op == BUILD_B;
        if (reviewed && !review_pair(job, error)) return FALSE;
        g_autofree char *built = agents_call(job, "build", error);
        if (!built || (reviewed && !review_pair(job, error))) return FALSE;
        if (reviewed) {
            // compare.mjs accepts only a canonical path, and verifies that the
            // registered directory has the expected identity on both passes.
            g_autofree char *project = g_path_get_dirname(job->project);
            job->workspace = g_strconcat(project, ".bloodstudio-", job->id, NULL);
        }
        job->text = g_build_filename(job->workspace, "build", "BloodStudio.rbxl", NULL);
        return TRUE;
    }
    g_autofree char *forked = agents_call(job, "fork", error);
    if (!forked) return FALSE;
    json_t *doc = json_loads(forked, JSON_REJECT_DUPLICATES, NULL);
    const char *path = json_string_value(json_object_get(doc, "root"));
    if (path && g_path_is_absolute(path) && !g_strcmp0(json_string_value(json_object_get(doc, "id")), job->id))
        job->workspace = g_strdup(path);
    json_decref(doc);
    if (!job->workspace) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Copy could not be verified.");
        return FALSE;
    }
    job->text = agents_call(job, "config", error);
    if (!job->text) return FALSE;
    if (!scoped_config(job->text, job->id)) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Missing workspace scope.");
        return FALSE;
    }
    return TRUE;
}

static void agents_work(GTask *task, gpointer source, gpointer data, GCancellable *cancel) {
    (void)source;
    (void)cancel;
    GError *error = NULL;
    if (!perform_job(data, &error)) g_task_return_error(task, error);
    else g_task_return_boolean(task, TRUE);
}

static void show_copies(Agents *a, json_t *list) {
    g_autoptr(GtkStringList) ids = gtk_string_list_new(NULL);
    size_t index;
    json_t *item;
    json_array_foreach(list, index, item) gtk_string_list_append(ids, json_string_value(item));
    size_t n = json_array_size(list);
    a->changing = TRUE;
    for (guint i = 0; i < 2; ++i) {
        gtk_drop_down_set_model(GTK_DROP_DOWN(a->side[i]), G_LIST_MODEL(ids));
        gtk_drop_down_set_selected(GTK_DROP_DOWN(a->side[i]), i < n ? i : GTK_INVALID_LIST_POSITION);
        gtk_widget_set_sensitive(a->side[i], n >= 2);
    }
    a->changing = FALSE;
    agents_clear(a);
    agents_status(a, n >= 2 ? "Compare two copies against the current project. No merge is performed."
                            : "Create at least two isolated copies, then load copies again.");
}

static void agents_done(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    Agents *a = g_object_get_data(source, "agents");
    AgentJob *job = g_task_get_task_data(G_TASK(result));
    g_autoptr(GError) error = NULL;
    g_task_propagate_boolean(G_TASK(result), &error);
    if (!gtk_window_get_child(a->window) || !gtk_widget_get_visible(GTK_WIDGET(a->window))) return;
    gtk_window_set_deletable(a->window, TRUE);
    gtk_widget_set_sensitive(a->inputs, TRUE);
    gtk_widget_set_sensitive(a->actions, TRUE);
    if (error) {
        if (job->op != BUILD_COPY) agents_clear(a);
        agents_status(a, error->message);
    } else if (job->op == LOAD_LIST) {
        show_copies(a, job->list);
    } else if (job->op == COMPARE) {
        a->revision = g_steal_pointer(&job->revision);
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text)), job->text, -1);
        for (int i = 0; i < 2; ++i) gtk_widget_set_sensitive(a->build_side[i], TRUE);
        g_autofree char *summary = g_strdup_printf("Changed files  %" JSON_INTEGER_FORMAT
            "    /    Conflicts  %" JSON_INTEGER_FORMAT "    /    Build only the copy you choose.",
            job->changes, job->conflicts);
        agents_status(a, summary);
    } else if (job->op == NEW_COPY) {
        a->workspace = g_steal_pointer(&job->workspace);
        a->config = g_steal_pointer(&job->text);
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(a->text)), a->config, -1);
        gtk_widget_set_sensitive(a->create, FALSE);
        gtk_widget_set_sensitive(a->copy, TRUE);
        gtk_widget_set_sensitive(a->build, TRUE);
        g_autofree char *dir=g_build_filename(a->workspace,"build","photos",NULL);
        if (g_file_test(dir,G_FILE_TEST_IS_DIR)) {
            gtk_widget_set_sensitive(a->preview, TRUE);
            g_autofree char *note=g_strdup_printf("Photo · Export frame.png into the isolated copy at %s",dir);
            agents_status(a, note);
        } else agents_status(a, "Only the isolated copy is writable through this configuration.");
    } else {
        g_free(a->workspace);
        a->workspace = g_steal_pointer(&job->workspace);
        agents_status(a, job->text);
        gtk_widget_set_sensitive(a->inspect, TRUE);
    }
}

static void agents_run(GtkButton *button, gpointer data) {
    Agents *a = data;
    GtkWidget *w = GTK_WIDGET(button);
    if (!gtk_widget_is_sensitive(w) || !a->project) return;
    AgentJob *job = g_new0(AgentJob, 1);
    job->op = w == a->load ? LOAD_LIST : w == a->compare ? COMPARE :
        w == a->build_side[0] ? BUILD_A : w == a->build_side[1] ? BUILD_B :
        w == a->build ? BUILD_COPY : NEW_COPY;
    job->entry = g_strdup(a->entry);
    job->project = g_strdup(a->project);
    job->left = g_strdup(selected_id(a, 0));
    job->right = g_strdup(selected_id(a, 1));
    job->id = g_strdup(job->op == BUILD_A ? job->left : job->op == BUILD_B ? job->right :
                       gtk_editable_get_text(GTK_EDITABLE(a->id)));
    if (job->op == BUILD_COPY) job->workspace = g_strdup(a->workspace);
    else if (job->op == BUILD_A || job->op == BUILD_B) job->revision = g_strdup(a->revision);
    else agents_clear(a);
    gtk_widget_set_sensitive(a->inputs, FALSE);
    gtk_widget_set_sensitive(a->actions, FALSE);
    gtk_widget_set_sensitive(a->inspect, FALSE);
    gtk_window_set_deletable(a->window, FALSE);
    agents_status(a, job->op == LOAD_LIST ? "Reading the local registry…" :
        job->op == COMPARE ? "Comparing source files…" :
        job->op == NEW_COPY ? "Preparing the local copy…" : "Verifying and building the copy with Rojo…");
    g_autoptr(GTask) task = g_task_new(a->window, NULL, agents_done, NULL);
    g_task_set_task_data(task, job, job_free);
    g_task_run_in_thread(task, agents_work);
}

static void agents_inspect(GtkButton *button, gpointer data) {
    Agents *a = data;
    if (!a->workspace || !gtk_widget_is_sensitive(GTK_WIDGET(button))) return;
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
    gtk_window_set_title(a->window, "BloodStudio  /  Agents");
    gtk_window_set_default_size(a->window, 760, 600);
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start(body, 18);
    gtk_widget_set_margin_end(body, 18);
    gtk_widget_set_margin_top(body, 18);
    gtk_widget_set_margin_bottom(body, 18);
    gtk_window_set_child(a->window, body);
    GtkWidget *head = gtk_label_new("Agents    /    Local Rojo project    /    MCP stdio");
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
    GtkWidget *review = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(a->inputs), review);
    a->load = agents_button(review, "Load copies", G_CALLBACK(agents_run), a);
    for (int i = 0; i < 2; ++i) {
        gtk_box_append(GTK_BOX(review), gtk_label_new(i ? "B" : "A"));
        a->side[i] = gtk_drop_down_new(NULL, NULL);
        gtk_widget_set_hexpand(a->side[i], TRUE);
        gtk_drop_down_set_enable_search(GTK_DROP_DOWN(a->side[i]), TRUE);
        gtk_box_append(GTK_BOX(review), a->side[i]);
        g_signal_connect(a->side[i], "notify::selected", G_CALLBACK(agents_changed), a);
    }
    a->compare = agents_button(review, "Compare", G_CALLBACK(agents_run), a);
    a->preview=gtk_check_button_new_with_label("Allow the MCP client to receive small Blood Photo previews");
    gtk_box_append(GTK_BOX(a->inputs), a->preview);
    g_signal_connect(a->preview, "toggled", G_CALLBACK(agents_preview), a);
    bs_missions(body);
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
    a->actions = actions;
    a->copy = agents_button(actions, "Copy MCP JSON", G_CALLBACK(agents_copy), a);
    a->build = agents_button(actions, "Build copy (.rbxl)", G_CALLBACK(agents_run), a);
    a->build_side[0] = agents_button(actions, "Build A", G_CALLBACK(agents_run), a);
    a->build_side[1] = agents_button(actions, "Build B", G_CALLBACK(agents_run), a);
    a->inspect = agents_button(actions, "Inspect build", G_CALLBACK(agents_inspect), a);
    g_signal_connect(a->id, "changed", G_CALLBACK(agents_reset), a);
    agents_reset(NULL, a);
    gtk_window_present(a->window);
}
