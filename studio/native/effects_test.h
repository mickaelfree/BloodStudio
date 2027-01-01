// SPDX-License-Identifier: GPL-3.0-only
// What scripts change beside the parts, for tests/studio_effects.sh, which
// writes the game: each key starts one change, and a colour says it is seen.
#define FX_PINK 255, 0, 255    // a highlight on a model of the file
#define FX_CYAN 0, 255, 255    // the same one, moved and repainted
static int fx_count(int r, int g, int b) { return spot_of(live.frame, r, g, b).count; }
// Points clearly more red than green, and green than blue.
static int fx_orange(int red) {
    if (!live.frame) return 0;
    int w = cairo_image_surface_get_width(live.frame), h = cairo_image_surface_get_height(live.frame), n = 0;
    size_t stride = (size_t)cairo_image_surface_get_stride(live.frame);
    const uint8_t *p = cairo_image_surface_get_data(live.frame);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w * 9 / 20; ++x) {
            const uint8_t *c = p + (size_t)y * stride + (size_t)x * 4;
            n += c[2] > red && c[2] > c[1] + 20 && c[1] > c[0] + 5;
        }
    return n;
}
static void fx_press(unsigned key) { require_test(live_pressed(key, 0), "a key of the game"); }
static gboolean effects_step(gpointer data) {
    (void)data;
    static int wait;
    static gint64 since;
    gint64 now = g_get_monotonic_time();
    if (wait == 1000) test_capture("effects-stuck.png");
    require_test(++wait < 1100, "effects test timeout");
    int before = test_step;
    FullView *edit = &full[FULL_EDIT], *play = &full[FULL_PLAY];
    switch (test_step) {
    case 0:
        if (!bs_binary_current() || !project_view || !edit->shown || edit->drawing) break;
        test_click(13);
        test_step = 1;
        break;
    case 1:
        if (!play->shown || !live.frame || now - since < 1000000) { if (!since && play->shown) since = now; break; }
        require_test(!fx_count(FX_PINK) && !fx_count(FX_CYAN), "nothing is marked yet");
        fx_press(GDK_KEY_z);
        test_step = 2;
        break;
    case 2: {
        Spot s = spot_of(live.frame, FX_PINK);
        if (s.count < 300) break;
        require_test(s.x < 0.45, "the chest is on the left");
        if (!test_capture("effects-mark.png")) break;
        g_print("effects: a script marks a model\n");
        fx_press(GDK_KEY_x);
        test_step = 3;
        break;
    }
    case 3: {
        Spot s = spot_of(live.frame, FX_CYAN);
        if (s.count < 20 || fx_count(FX_PINK)) break;
        require_test(s.x > 0.55, "the lamp is on the right");
        g_print("effects: the mark changes its model and its colour\n");
        fx_press(GDK_KEY_c);
        test_step = 4;
        break;
    }
    case 4:
        if (fx_count(FX_CYAN)) break;
        g_print("effects: Enabled = false\n");
        fx_press(GDK_KEY_v);
        test_step = 5;
        break;
    case 5: {
        Spot s = spot_of(live.frame, FX_CYAN);
        if (s.count < 300) break;
        require_test(fabs(s.x - 0.5) < 0.1, "the player is in the middle");
        if (!test_capture("effects-player.png")) break;
        g_print("effects: the player is marked\n");
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 6;
        break;
    }
    case 6:
        if (play->shown || play->child) break;
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 7;
        break;
    case 7:
        if (!play->shown || fx_count(FX_CYAN) < 300) break;
        g_print("effects: told again to a new program\n");
        fx_press(GDK_KEY_b);
        test_step = 8;
        break;
    case 8:
        if (fx_count(FX_CYAN)) break;
        g_print("effects: Destroy\n");
        fx_press(GDK_KEY_l);
        test_step = 20;
        break;
    case 20: { // the chest grows and turns orange
        if (fx_orange(40) < 2000) break;
        if (!test_capture("effects-tween.png")) break;
        g_print("effects: TweenService changes the colour, the size and the transparency\n");
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 99;
        break;
    }
    case 99:
        if (live_on || mode) break;
        g_print("Effects OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}
