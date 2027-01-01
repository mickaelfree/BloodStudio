// SPDX-License-Identifier: GPL-3.0-only
// Run the studio command beside this program without blocking the window.
static bool said(const char *text);
static guint game_timer;
static bool game_busy;
// A save that arrives during an update is shared as soon as it ends.
static char *share_next, *share_verb;

bool bs_studio(const uint8_t *root, size_t rn, const uint8_t *command, size_t cn);

static void project_done(GObject *source, GAsyncResult *result, gpointer data) {
    (void)data;
    g_autofree char *text = NULL;
    if (!g_subprocess_communicate_utf8_finish(G_SUBPROCESS(source), result, &text, NULL, NULL))
        g_clear_pointer(&text, g_free);
    game_busy = false;
    bs_path(120, text ? text : "");
    if (share_next) {
        g_autofree char *root = g_steal_pointer(&share_next), *verb = g_steal_pointer(&share_verb);
        bs_studio((const uint8_t *)root, strlen(root), (const uint8_t *)verb, strlen(verb));
    }
}

// "share --yes REVISION": the folder goes after the first word.
bool bs_studio(const uint8_t *root, size_t rn, const uint8_t *command, size_t cn) {
    g_autofree char *dir = copy_text(root, rn);
    g_autofree char *verb = copy_text(command, cn);
    if (game_busy) {
        if (!g_str_has_prefix(verb, "share")) return false;
        g_free(share_next);
        g_free(share_verb);
        share_verb = g_steal_pointer(&verb);
        share_next = g_steal_pointer(&dir);
        return true;
    }
    g_autofree char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return false;
    g_autofree char *here = g_path_get_dirname(exe);
    g_autofree char *studio = g_build_filename(here, "studio", NULL);
    g_auto(GStrv) words = g_strsplit(verb, " ", 3);
    const char *more = words[1];
    g_autoptr(GSubprocess) child = g_subprocess_new(
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL,
        studio, words[0], dir, more, more ? words[2] : NULL, NULL);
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
        // Only the scripts of the game decide who wins.
        if (mode != 1 || !live_on || !said(" wins")) break;
        g_print("scripts ran\n"); fflush(stdout);
        test_step = 20;
        break;
    case 20:
        if (!test_capture("game-play.png")) break;
        test_click(15);
        test_step = 3;
        break;
    case 3:
        if (mode != 0 || live_on) break;
        test_click(9);
        test_step = 4;
        break;
    case 4:
        if (!strstr(gtk_label_get_text(GTK_LABEL(title)), "•")) break;
        test_click(3);
        test_step = 5;
        break;
    case 5: // Saved here. Nothing is online before the second press.
        if (!said("Ctrl+S encore pour envoyer")) break;
        test_click(3);
        test_step = 6;
        break;
    case 6:
        if (!strstr(gtk_label_get_text(GTK_LABEL(message)), "publié sur Git")) break;
        g_print("Game OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

extern void *bs_binary_current(void);
extern bool bs_edit_test_hit(void *v, double x, double y, const char *name);
extern double bs_edit_test_view(void *v);
extern bool bs_edit_test_pick(void *v, const char *name);
extern const char *bs_edit_test_name(void *v);
extern const char *bs_edit_test_hint(void *v);
extern bool bs_edit_test_dense(void *v);
extern void bs_edit_test_orbit(void *v);
extern bool bs_edit_test_filled(void *v);

// tests/studio_play.sh plays invented games here. BLOODSTUDIO_TEST_PLAY names
// the game: small, big, loop, screens or new.
static void play_point(double x, double y) {
    g_autoptr(GListModel) all = gtk_widget_observe_controllers(live.view);
    for (guint i = 0; i < g_list_model_get_n_items(all); i++) {
        g_autoptr(GObject) one = g_list_model_get_item(all, i);
        if (GTK_IS_EVENT_CONTROLLER_MOTION(one)) g_signal_emit_by_name(one, "motion", x, y);
    }
}
static gboolean play_step(gpointer data) {
    const char *kind = data;
    static int wait, pictures;
    static double view;
    static char *line;
    static gint64 last, slowest, since;
    static int64_t frames;
    gint64 now = g_get_monotonic_time();
    if (last && now - last > slowest) slowest = now - last;
    last = now;
    require_test(++wait < 1200, "play test timeout");
    int before = test_step;
    void *v = bs_binary_current();
    switch (test_step) {
    case 0:
        if (!strcmp(kind, "new")) {
            if (!gtk_widget_is_sensitive(buttons[13])) break;
            test_click(13);
            test_step = 30;
            break;
        }
        if (!v || !project_view || !said("Jeu Roblox ouvert")) break;
        require_test(bs_edit_test_pick(v, "Start"), "Start in Explorer");
        test_step = 1;
        break;
    case 1:
        if (!pictures && !test_capture("play-before.png")) break;
        if (!strcmp(kind, "big")) {
            // Then its camera turns, one picture after the other.
            if (!pictures) require_test(bs_edit_test_dense(v), "a large place is drawn");
            if (pictures == 1) slowest = 0; // without the time of the capture
            if (++pictures <= 40) { bs_edit_test_orbit(v); break; }
            if (bs_binary_pending()) break;
            require_test(bs_edit_test_filled(v), "the edited place fills its view");
            g_print("big: turning the edited place, longest pause %d ms\n", (int)(slowest / 1000));
            pictures = 0;
        }
        view = bs_edit_test_view(v);
        line = g_strdup(gtk_label_get_text(GTK_LABEL(hints)));
        require_test(gtk_widget_is_sensitive(buttons[13]) && gtk_widget_is_sensitive(test_bar), "Play can be clicked");
        test_click(13);
        slowest = 0;
        test_step = 2;
        break;
    case 2:
        if (!live_on || !test_capture("play-loading.png")) break;
        if (strcmp(kind, "small")) { test_step = 5; break; }
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 3;
        break;
    case 3:
        if (live_on || !said("Partie arrêtée. Le jeu est intact.")) break;
        require_test(mode == 0 && gtk_stack_get_visible_child(GTK_STACK(stack)) == canvas, "loading cancelled");
        test_click(13);
        test_step = 5;
        break;
    case 5:
        if (!strcmp(kind, "loop")) {
            if (!said("Loop.server.luau:3")) break;
            require_test(!live_on && mode == 0, "the play stopped, not the editor");
            test_step = 9;
            break;
        }
        if (!said("En jeu")) break;
        since = now;
        slowest = 0;
        frames = live.pictures;
        wait = 0;
        test_step = 6;
        break;
    case 6: // Let it run for two seconds, then look.
        if (now - since < 2000000) break;
        g_print("%s: %" G_GINT64_FORMAT " pictures in 2 s, longest pause %d ms\n", kind, live.pictures - frames, (int)(slowest / 1000));
        require_test(live.pictures - frames >= 20, "the play moves in real time");
        require_test(slowest < 250000, "the window never waits for the game or the picture");
        if (!test_capture("play-start.png")) break;
        if (!strcmp(kind, "big")) { test_step = 8; break; }
        if (!strcmp(kind, "screens")) {
            // The first button of the bar at the bottom opens the shop.
            play_point(live.w / 2.0 - 198, live.h - 52);
            post(152, 1, live.w / 2.0f - 198, live.h - 52);
            since = now;
            test_step = 10;
            break;
        }
        require_test(said("Bad.server.luau:3: "), "script error with its line");
        post(152, 1, 100, 80); // the button of the game, below the bar of Roblox
        test_step = 21;
        break;
    case 21:
        // A message is found once.
        if (!said("shop open")) break;
        test_step = 22;
        break;
    case 22:
        if (!test_capture("play-button.png")) break;
        gtk_widget_grab_focus(live.view);
        require_test(live_pressed(GDK_KEY_w, 0), "walk");
        test_step = 7;
        break;
    case 7: // The pad teleports the player and changes the world.
        if (!pictures) {
            if (!said("Main.server.luau:14: moved")) break;
            keys = 0;
            since = now;
            pictures = 1;
        }
        if (now - since < 500000 || !test_capture("play-moved.png")) break;
        test_step = 15;
        break;
    case 15: // No key is held: the belt under the feet does it.
        for (GtkWidget *w = message; w; w = gtk_widget_get_next_sibling(w)) // `said` would clear the errors
            if (strstr(gtk_label_get_text(GTK_LABEL(w)), "carried")) test_step = 12;
        break;
    case 12: { // An error of the play opens its script, on its line.
        GtkWidget *found = NULL;
        gtk_drop_down_set_selected(GTK_DROP_DOWN(log_level), 1);
        for (GtkWidget *w = message; w; w = gtk_widget_get_next_sibling(w)) {
            bool error = !g_strcmp0(g_object_get_data(G_OBJECT(w), "level"), "error");
            require_test(gtk_widget_get_visible(w) == error, "only errors are shown");
            if (error && strstr(gtk_label_get_text(GTK_LABEL(w)), "Odd.server.luau:203")) found = w;
        }
        if (!found) break;
        if (!test_capture("play-errors.png")) break;
        open_place(found);
        test_step = 13;
        break;
    }
    case 13:
        if (live_on || mode != 0 || !code_shown) break;
        require_test(cursor_line() == 203, "the line of the error");
        if (GPOINTER_TO_INT(g_object_get_data(G_OBJECT(code_view), "center")) > 0) break;
        GdkRectangle seen, at;
        GtkTextIter spot;
        gtk_text_view_get_visible_rect(GTK_TEXT_VIEW(code_view), &seen);
        gtk_text_buffer_get_iter_at_mark(code_text, &spot, gtk_text_buffer_get_insert(code_text));
        gtk_text_view_get_iter_location(GTK_TEXT_VIEW(code_view), &spot, &at);
        if (abs(at.y + at.height / 2 - seen.y - seen.height / 2) >= seen.height / 8)
            g_print("line at %d + %d, seen %d + %d\n", at.y, at.height, seen.y, seen.height);
        require_test(abs(at.y + at.height / 2 - seen.y - seen.height / 2) < seen.height / 8, "the error is in the middle");
        gtk_drop_down_set_selected(GTK_DROP_DOWN(log_level), 0);
        if (!test_capture("play-script.png")) break;
        require_test(project_key(GDK_KEY_Escape, 0), "back to the game");
        test_step = 14;
        break;
    case 14:
        test_step = 9;
        break;
    case 8:
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 9;
        break;
    case 10:
        if (!pictures) { pictures = said("shop open"); since = now; break; }
        if (now - since < 500000 || !test_capture("play-screens.png")) break;
        // The wheel over the list, not over the camera.
        play_point(live.w * 0.21, live.h * 0.5);
        post(153, 0, 0, -3);
        pictures = 0;
        test_step = 11;
        break;
    case 11:
        if (!pictures) { pictures = said("list 180"); since = now; break; }
        if (now - since < 500000 || !test_capture("play-scrolled.png")) break;
        test_step = 8;
        break;
    case 30: // A game made here, without a Roblox file: its screens are shown too.
        if (!pictures) { pictures = said("En jeu"); since = now; break; }
        if (now - since < 500000 || !test_capture("play-new.png")) break;
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 31;
        break;
    case 31:
        if (live_on || mode != 0) break;
        g_print("Play OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    case 9:
        if (live_on || mode != 0) break;
        require_test(gtk_stack_get_visible_child(GTK_STACK(stack)) == canvas && !timer, "back to the edited game");
        require_test(bs_edit_test_view(v) == view && !strcmp(bs_edit_test_name(v), "Start"), "camera and selection kept");
        require_test(!strcmp(line, gtk_label_get_text(GTK_LABEL(hints))), "same line under the window");
        if (!test_capture("play-after.png")) break;
        g_print("Play OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}

// The full picture (full_view.h) in the edited place, in a play, and the choice
// between it and the boxes.
// Where the full picture stands, for a test that waited too long.
static void full_told(int waited, const FullView *v) {
    if (waited != 1490) return;
    g_print("step %d: program %d, given up %d, shown %d, drawing %d for %d ms, pictures %d, missing %d, detail %.2f, output %s\n", test_step, v->child != NULL, v->gave_up,
            v->shown, v->drawing, (int)((g_get_monotonic_time() - v->asked) / 1000), (int)v->pictures, v->missing, v->detail, gtk_label_get_text(GTK_LABEL(message)));
}
static bool in_output(const char *text) {
    for (GtkWidget *w = message; w; w = gtk_widget_get_next_sibling(w))
        if (gtk_widget_get_visible(w) && strstr(gtk_label_get_text(GTK_LABEL(w)), text)) return true;
    return false;
}
// The light behind the part that a script removed at the start.
static bool light_seen(void) {
    if (!live.frame) return false;
    int w = cairo_image_surface_get_width(live.frame), h = cairo_image_surface_get_height(live.frame);
    const uint8_t *p = cairo_image_surface_get_data(live.frame) + (size_t)(h * 0.40) * (size_t)cairo_image_surface_get_stride(live.frame) + (size_t)(w / 2) * 4;
    return p[0] > 200 && p[1] > 200;
}
// The copy of a model kept in ReplicatedStorage: a pink point with the sky at
// its sides, where a box would be pink from side to side.
static bool copy_seen(void) {
    if (!live.frame) return false;
    int w = cairo_image_surface_get_width(live.frame), h = cairo_image_surface_get_height(live.frame);
    const uint8_t *row = cairo_image_surface_get_data(live.frame) + (size_t)(h * 0.215) * (size_t)cairo_image_surface_get_stride(live.frame);
    const uint8_t *mid = row + (size_t)(w * 0.5 - h * 0.238) * 4, *side = row + (size_t)(w * 0.5 - h * 0.281) * 4;
    return mid[2] > 120 && mid[1] < 90 && side[1] > 150;
}
static gboolean full_step(gpointer data) {
    (void)data;
    static int wait;
    static gint64 since;
    static int64_t pictures;
    gint64 now = g_get_monotonic_time();
    require_test(++wait < 1500, "full picture test timeout");
    int before = test_step;
    FullView *edit = &full[FULL_EDIT], *play = &full[FULL_PLAY];
    void *v = bs_binary_current();
    full_told(wait, live_on ? play : edit);
    switch (test_step) {
    case 0:
        if (!v || !project_view || !said("Jeu Roblox ouvert")) break;
        require_test(bs_edit_test_pick(v, "Start"), "Start in Explorer");
        g_print("full: opened\n");
        test_step = 1;
        break;
    case 1:
        if (!edit->shown || edit->drawing || edit->missing < 0) break;
        require_test(edit->total > 0 && !edit->missing, "every shape was read");
        if (!test_capture("full-edit.png")) break;
        g_print("full: the edited place, %d files\n", edit->total);
        require_test(bs_edit_test_filled(v), "the picture fills the view");
        // The middle of these three in the picture, as points of the 4:3 field.
        require_test(bs_edit_test_hit(v, 320, 380, "Start") && bs_edit_test_hit(v, 247, 218, "Ball") &&
                     bs_edit_test_hit(v, 320, 150, "Glow"), "a click finds what is drawn there");
        pictures = edit->pictures;
        bs_edit_test_orbit(v);
        test_step = 2;
        break;
    case 2:
        if (bs_binary_pending() || edit->drawing || edit->pictures == pictures) break;
        if (!test_capture("full-turned.png")) break;
        test_click(13);
        test_step = 3;
        break;
    case 3:
        // `said` would clear the panel: what the game wrote must stay in it.
        if (!in_output("En jeu")) break;
        require_test(in_output("loading") && in_output("careful"), "the first lines of the game are in Output");
        test_step = 4;
        break;
    case 4:
        if (!play->shown || play->missing < 0) break;
        since = now;
        pictures = play->pictures;
        test_step = 5;
        break;
    case 5:
        if (now - since < 2000000) break;
        g_print("full: %" G_GINT64_FORMAT " pictures of the play in 2 s\n", play->pictures - pictures);
        require_test(play->shown && play->pictures > pictures, "the play moves in full");
        require_test(light_seen(), "a part removed at the start is not drawn");
        if (!test_capture("full-play.png")) break;
        require_test(copy_seen(), "a copy made by a script has the form of its model");
        require_test(live_pressed(GDK_KEY_s, 0), "walk");
        since = now;
        test_step = 9;
        break;
    case 9: // Towards the camera: the face, an arm and a leg forward.
        if (now - since < 350000) break;
        if (!test_capture("full-walk.png")) break;
        keys = 0;
        g_signal_emit_by_name(full_choice, "clicked");
        since = now;
        pictures = live.pictures;
        test_step = 6;
        break;
    case 6: // The boxes take over at once, without stopping the play.
        if (now - since < 300000) break;
        require_test(live_on && !play->shown && !play->child && live.pictures > pictures, "boxes");
        require_test(!strcmp(gtk_button_get_label(GTK_BUTTON(full_choice)), "Rendu : rapide"), "the choice is named");
        if (!test_capture("full-fast.png")) break;
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 7;
        break;
    case 7: // Everything is told again to a new program.
        if (!play->shown || play->missing < 0) break;
        if (!test_capture("full-again.png")) break;
        require_test(light_seen(), "the new program knows what was removed");
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 8;
        break;
    case 8:
        if (live_on || mode || !edit->shown || edit->drawing) break;
        require_test(!play->child && !live.frame, "nothing stays behind");
        g_print("Full OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}

// The files come from a false Roblox on this machine, after a press on the button.
static gboolean download_step(gpointer data) {
    (void)data;
    static int wait;
    require_test(++wait < 1500, "download test timeout");
    FullView *edit = &full[FULL_EDIT];
    full_told(wait, edit);
    if (test_step == 0) {
        if (!bs_binary_current() || !project_view || !edit->shown || edit->missing < 0) return G_SOURCE_CONTINUE;
        require_test(edit->missing == 2, "two files are missing");
        require_test(gtk_widget_get_visible(full_get), "the download is offered");
        require_test(!strcmp(gtk_button_get_label(GTK_BUTTON(full_get)), "Télécharger les formes (2)"), "the button says how many");
        g_signal_emit_by_name(full_get, "clicked");
        require_test(!gtk_widget_get_visible(full_get), "one download at a time");
        test_step = 1;
    } else if (test_step == 1) {
        if (!in_output("Formes et images téléchargées.") || edit->missing || edit->drawing) return G_SOURCE_CONTINUE;
        require_test(!gtk_widget_get_visible(full_get), "nothing more to download");
        if (!test_capture("full-downloaded.png")) return G_SOURCE_CONTINUE;
        g_print("Download OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

#include "boards_test.h"
#include "effects_test.h"

// The program of the full picture is absent or fails: boxes, and nothing stops.
static gboolean boxes_step(gpointer data) {
    (void)data;
    static int wait;
    require_test(++wait < 1500, "boxes test timeout");
    if (test_step == 0) {
        if (!bs_binary_current() || !project_view || !full[FULL_EDIT].gave_up) return G_SOURCE_CONTINUE;
        require_test(!full[FULL_EDIT].child && !full[FULL_EDIT].shown, "no picture");
        require_test(!strcmp(gtk_button_get_label(GTK_BUTTON(full_choice)), "Rendu : rapide"), "the button tells the truth");
        test_click(13);
        test_step = 1;
    } else if (test_step == 1) {
        if (!in_output("En jeu") || !full[FULL_PLAY].gave_up || live.pictures < 20) return G_SOURCE_CONTINUE;
        require_test(live.frame && !full[FULL_PLAY].shown, "boxes in the play");
        g_print("Boxes OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

extern cairo_surface_t *bs_photo_capture(void); // paint.c: what is drawn for the scene
// Without grid or outline, the frame is the picture (the compass is at the right).
static bool scene_is_picture(void) {
    cairo_surface_t *drawn = bs_photo_capture();
    if (!drawn) return false;
    if (!full_scene) { cairo_surface_destroy(drawn); return false; }
    int w = cairo_image_surface_get_width(drawn), h = cairo_image_surface_get_height(drawn);
    bool same = cairo_image_surface_get_width(full_scene) == w && cairo_image_surface_get_height(full_scene) == h;
    for (int y = 0; same && y < h; ++y) {
        const uint8_t *a = cairo_image_surface_get_data(drawn) + (size_t)y * (size_t)cairo_image_surface_get_stride(drawn);
        const uint8_t *b = cairo_image_surface_get_data(full_scene) + (size_t)y * (size_t)cairo_image_surface_get_stride(full_scene);
        // The edge of a face mixes the picture with itself, to one unit.
        for (int x = 0; same && x < w * 3 / 4 * 4; ++x) same = x % 4 == 3 || abs(a[x] - b[x]) <= 3;
    }
    cairo_surface_destroy(drawn);
    return same;
}
// The blocks of a new game: the picture stands behind the grid and the outline.
static gboolean scene_step(gpointer data) {
    (void)data;
    static int wait;
    static int64_t before;
    require_test(++wait < 1500, "scene test timeout");
    FullView *v = &full[FULL_SCENE];
    full_told(wait, v);
    bool idle = v->shown && !v->drawing && g_queue_is_empty(&queue);
    float w = (float)gtk_widget_get_width(canvas), h = (float)gtk_widget_get_height(canvas);
    switch (test_step) {
    case 0:
        if (!count_parts("Ground") || !idle || !scene_is_picture()) break;
        if (!test_capture("scene.png")) break;
        post(35, 11, w * 0.5f, h * 0.6f);
        post(37, 0, w * 0.5f, h * 0.6f);
        post(19, 0, 0, 0); // the grid
        test_step = 1;
        break;
    case 1:
        if (!idle || scene_is_picture()) break; // the grid and the outline are drawn
        if (!test_capture("scene-picked.png")) break;
        before = v->pictures;
        post(35, 3, 200, 100);
        post(36, 0, 90, 20);
        post(37, 0, 180, 40);
        test_step = 2;
        break;
    case 2:
        if (!idle || v->pictures == before) break;
        if (!test_capture("scene-turned.png")) break;
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 3;
        break;
    case 3:
        if (v->child || !g_queue_is_empty(&queue)) break;
        if (!test_capture("scene-fast.png")) break;
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 4;
        break;
    case 4:
        if (!idle) break;
        if (!test_capture("scene-again.png")) break;
        g_print("Scene OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

void bs_game_test(const uint8_t *folder, size_t len) {
    test_dir = copy_text(folder, len);
    test_step = 0;
    if (!g_strcmp0(g_getenv("BLOODSTUDIO_TEST_FULL"), "download")) { g_timeout_add(20, download_step, NULL); return; }
    if (!g_strcmp0(g_getenv("BLOODSTUDIO_TEST_FULL"), "spell")) { g_timeout_add(20, spell_step, NULL); return; }
    if (!g_strcmp0(g_getenv("BLOODSTUDIO_TEST_FULL"), "effects")) { g_timeout_add(20, effects_step, NULL); return; }
    if (!g_strcmp0(g_getenv("BLOODSTUDIO_TEST_FULL"), "boards")) { g_timeout_add(20, boards_step, NULL); return; }
    if (!g_strcmp0(g_getenv("BLOODSTUDIO_TEST_FULL"), "boxes")) { g_timeout_add(20, boxes_step, NULL); return; }
    if (!g_strcmp0(g_getenv("BLOODSTUDIO_TEST_FULL"), "scene")) { g_timeout_add(20, scene_step, NULL); return; }
    if (g_getenv("BLOODSTUDIO_TEST_FULL")) { g_timeout_add(20, full_step, NULL); return; }
    const char *play = g_getenv("BLOODSTUDIO_TEST_PLAY");
    if (play) { g_timeout_add(20, play_step, (gpointer)play); return; }
    g_timeout_add(200, game_step, NULL);
}
