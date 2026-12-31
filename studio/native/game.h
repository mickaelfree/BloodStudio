// SPDX-License-Identifier: GPL-3.0-only
// Run the studio command beside this program without blocking the window.
static guint game_timer;
static bool game_busy;
// A save that arrives during an update is shared as soon as it ends.
static char *share_next;

bool bs_studio(const uint8_t *root, size_t rn, const uint8_t *command, size_t cn);

static void project_done(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    g_autofree char *text = NULL;
    if (!g_subprocess_communicate_utf8_finish(G_SUBPROCESS(source), result, &text, NULL, NULL))
        g_clear_pointer(&text, g_free);
    game_busy = false;
    bs_path(120, text ? text : "");
    if (share_next) {
        g_autofree char *root = g_steal_pointer(&share_next);
        bs_studio((const uint8_t *)root, strlen(root), (const uint8_t *)"share", 5);
    }
}

bool bs_studio(const uint8_t *root, size_t rn, const uint8_t *command, size_t cn) {
    g_autofree char *dir = copy_text(root, rn);
    g_autofree char *verb = copy_text(command, cn);
    if (game_busy) {
        if (strcmp(verb, "share")) return false;
        g_free(share_next);
        share_next = g_steal_pointer(&dir);
        return true;
    }
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return false;
    g_autofree char *here = g_path_get_dirname(exe);
    g_autofree char *studio = g_build_filename(here, "studio", NULL);
    g_autoptr(GSubprocess) child = g_subprocess_new(
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL,
        studio, verb, dir, NULL);
    if (!child) return false;
    game_busy = true;
    g_subprocess_communicate_utf8_async(child, NULL, NULL, project_done, NULL);
    return true;
}

static gboolean game_tick(gpointer data) {
    (void)data;
    if (!game_busy) post(121, 0, 0, 0);
    return G_SOURCE_CONTINUE;
}

void bs_follow_game(bool on) {
    if (game_timer) { g_source_remove(game_timer); game_timer = 0; }
    // Tests use a short period. People get a new version within ten seconds.
    const char *period = g_getenv("BLOODSTUDIO_SYNC_MS");
    guint ms = period ? (guint)CLAMP(atoi(period), 100, 60000) : 10000;
    if (on) game_timer = g_timeout_add(ms, game_tick, NULL);
}

// The test script moves the online version forward while this window is open.
static gboolean game_step(gpointer data) {
    (void)data;
    static int wait;
    require_test(++wait < 150, "game test timeout");
    switch (test_step) {
    case 0:
        if (count_parts("Ground") != 1) break;
        require_test(count_parts("Bridge") == 0, "first version");
        if (!test_capture("game.png")) break;
        g_print("game opened\n"); fflush(stdout);
        test_step = 1;
        break;
    case 1:
        if (count_parts("Bridge") != 1) break;
        g_print("update received\n"); fflush(stdout);
        if (!test_capture("game-updated.png")) break;
        test_click(13);
        test_step = 2;
        break;
    case 2:
        if (mode != 1 || !strstr(gtk_label_get_text(GTK_LABEL(message)), "YOU WIN")) break;
        g_print("scripts ran\n"); fflush(stdout);
        if (!test_capture("game-play.png")) break;
        test_click(15);
        test_step = 3;
        break;
    case 3:
        if (mode != 0) break;
        test_click(9);
        test_step = 4;
        break;
    case 4:
        if (!strstr(gtk_label_get_text(GTK_LABEL(title)), "•")) break;
        test_click(3);
        test_step = 5;
        break;
    case 5:
        if (!strstr(gtk_label_get_text(GTK_LABEL(message)), "publié sur Git")) break;
        g_print("Game OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

void bs_game_test(const uint8_t *folder, size_t len) {
    test_dir = copy_text(folder, len);
    test_step = 0;
    g_timeout_add(200, game_step, NULL);
}
