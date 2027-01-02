// SPDX-License-Identifier: GPL-3.0-only
// What scripts change beside the parts, for tests/studio_effects.sh, which
// writes the game: each key starts one change, and a colour says it is seen.
#define FX_PINK 255, 0, 255    // a highlight on a model of the file
#define FX_CYAN 0, 255, 255    // the same one, moved and repainted
// A busy machine draws smaller pictures (full_view.h): points are counted as if each
// picture had the 1040 by 395 points of this window, else a slow day looks like a fault.
static int fx_whole(double n) {
    if (!live.frame) return 0;
    return (int)(n * 1040 * 395 / ((double)cairo_image_surface_get_width(live.frame) * cairo_image_surface_get_height(live.frame)));
}
static Spot fx_spot(int r, int g, int b) { Spot s = spot_of(live.frame, r, g, b); s.count = fx_whole(s.count); return s; }
static int fx_count(int r, int g, int b) { return fx_spot(r, g, b).count; }
// Points of a zone, from 0 to 1, whose strongest colour is this one (2 red,
// 1 green, 0 blue), at least `least` and far above the two others.
static int fx_hue(int channel, int least, int above, double x0, double x1) {
    if (!live.frame) return 0;
    int w = cairo_image_surface_get_width(live.frame), h = cairo_image_surface_get_height(live.frame), n = 0;
    size_t stride = (size_t)cairo_image_surface_get_stride(live.frame);
    const uint8_t *p = cairo_image_surface_get_data(live.frame);
    for (int y = 0; y < h; ++y)
        for (int x = (int)(w * x0); x < (int)(w * x1); ++x) {
            const uint8_t *c = p + (size_t)y * stride + (size_t)x * 4;
            int a = c[(channel + 1) % 3], b = c[(channel + 2) % 3], v = c[channel];
            n += v >= least && v > a + above && v > b + above;
        }
    return fx_whole(n);
}
// The light of the sky, at the top of the picture.
static int fx_sky(void) {
    if (!live.frame) return 0;
    const uint8_t *c = cairo_image_surface_get_data(live.frame) + (size_t)cairo_image_surface_get_stride(live.frame) * 4 + (size_t)cairo_image_surface_get_width(live.frame) / 2 * 4;
    return c[0] + c[1] + c[2];
}
// Sharp borders of the picture, and its whole light.
static int fx_edges(void) {
    if (!live.frame) return 0;
    int w = cairo_image_surface_get_width(live.frame), h = cairo_image_surface_get_height(live.frame), n = 0;
    size_t stride = (size_t)cairo_image_surface_get_stride(live.frame);
    const uint8_t *p = cairo_image_surface_get_data(live.frame);
    for (int y = 0; y < h; ++y)
        for (int x = 1; x < w; ++x) {
            const uint8_t *c = p + (size_t)y * stride + (size_t)x * 4;
            n += abs(c[0] - c[-4]) + abs(c[1] - c[-3]) + abs(c[2] - c[-2]) > 60;
        }
    return n * 1040 / w; // borders are lines
}
static double fx_light(void) {
    if (!live.frame) return 0;
    int w = cairo_image_surface_get_width(live.frame), h = cairo_image_surface_get_height(live.frame);
    size_t stride = (size_t)cairo_image_surface_get_stride(live.frame);
    const uint8_t *p = cairo_image_surface_get_data(live.frame);
    double sum = 0;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w * 4; ++x) if (x % 4 != 3) sum += p[(size_t)y * stride + (size_t)x];
    return sum / (3.0 * w * h);
}
static void fx_press(unsigned key) { // down and up: a second time is heard too
    require_test(live_pressed(key, 0), "a key of the game");
    live_key(key, false);
}
static gboolean effects_step(gpointer data) {
    (void)data;
    static int wait;
    static gint64 since;
    static int red;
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
        fx_press(GDK_KEY_y);
        test_step = 2;
        break;
    case 2: {
        Spot s = fx_spot(FX_PINK);
        if (s.count < 300) break;
        require_test(s.x < 0.45, "the chest is on the left");
        if (!test_capture("effects-mark.png")) break;
        g_print("effects: a script marks a model\n");
        fx_press(GDK_KEY_x);
        test_step = 3;
        break;
    }
    case 3: {
        Spot s = fx_spot(FX_CYAN);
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
        Spot s = fx_spot(FX_CYAN);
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
        require_test(!strncmp(bs_edit_test_hint(bs_binary_current()), "ZQSD", 4), "the keys of the play stay on screen");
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
    case 20: // the chest grows and turns orange
        if (fx_hue(2, 40, 15, 0, 0.45) < 2000) break;
        if (!test_capture("effects-tween.png")) break;
        g_print("effects: TweenService changes the colour, the size and the transparency\n");
        fx_press(GDK_KEY_n);
        test_step = 21;
        break;
    case 21: // Emit(30) in a copied model, the emitter itself is off
        if (fx_hue(1, 120, 50, 0.3, 0.7) < 1500) break;
        if (!test_capture("effects-burst.png")) break;
        g_print("effects: Emit in a copied model\n");
        test_step = 22;
        break;
    case 22: // the model goes after 3 seconds
        if (fx_hue(1, 120, 50, 0.3, 0.7)) break;
        g_print("effects: the copy goes with its particles\n");
        red = fx_hue(2, 60, 25, 0.5, 1);
        fx_press(GDK_KEY_m);
        test_step = 23;
        break;
    case 23: // a beam from the chest to the lamp, whose light turns red
        if (fx_hue(0, 120, 60, 0.35, 0.65) < 300 || fx_hue(2, 60, 25, 0.5, 1) < red + 1000) break;
        if (!test_capture("effects-beam.png")) break;
        g_print("effects: a new beam, and a lamp that changes\n");
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 24;
        break;
    case 24:
        if (play->shown || play->child) break;
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 25;
        break;
    case 25:
        if (!play->shown || fx_hue(0, 120, 60, 0.35, 0.65) < 300 || fx_hue(2, 60, 25, 0.5, 1) < red + 1000) break;
        g_print("effects: told again to a new program\n");
        red = fx_count(240, 240, 240);
        fx_press(GDK_KEY_g);
        test_step = 26;
        break;
    case 26: // Fire on the head: its flames are nearly white
        if (fx_count(240, 240, 240) < red + 700) break;
        if (!test_capture("effects-fire.png")) break;
        g_print("effects: fire, smoke and sparkles on the player\n");
        require_test(fx_count(255, 200, 0) < 100, "not Neon yet");
        fx_press(GDK_KEY_k);
        test_step = 27;
        break;
    case 27: // Neon: its own light, whatever falls on it
        if (fx_count(255, 200, 0) < 1000) break;
        if (!test_capture("effects-neon.png")) break;
        g_print("effects: Material\n");
        red = fx_sky();
        fx_press(GDK_KEY_j);
        test_step = 28;
        break;
    case 28: // 23 o'clock
        if (fx_sky() > red / 2) break;
        if (!test_capture("effects-night.png")) break;
        g_print("effects: Lighting and Atmosphere\n");
        red = fx_count(225, 225, 0); // the chest is nearly as yellow
        fx_press(GDK_KEY_f);
        test_step = 29;
        break;
    case 29: // from the left to the right, above the player
        if (fx_count(225, 225, 0) < red + 3000) break;
        if (!test_capture("effects-trail.png")) break;
        g_print("effects: a trail behind a moving part\n");
        test_step = 30;
        break;
    case 30:
        if (!in_output("ball gone") || fx_count(225, 225, 0) > red + 100) break;
        require_test(!in_output("died"), "the player stays where it is");
        g_print("effects: the trail goes with its part\n");
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 99;
        break;
    case 99:
        if (live_on || mode) break;
        g_print("Effects OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}

// A click on a part: particles, a light, a beam and a trail on a part that
// moves, then nothing is left.
static gboolean spell_step(gpointer data) {
    (void)data;
    static double light;
    static int sharp, wait, calm;
    static int blasts;
    static gint64 since;
    gint64 now = g_get_monotonic_time();
    if (wait == 1000) test_capture("spell-stuck.png");
    require_test(++wait < 1100, "spell test timeout");
    int before = test_step;
    FullView *edit = &full[FULL_EDIT], *play = &full[FULL_PLAY];
    Spot trail = fx_spot(25, 170, 145), beam = fx_spot(215, 90, 230);
    switch (test_step) {
    case 0:
        if (!bs_binary_current() || !project_view || !edit->shown || edit->drawing) break;
        test_click(13);
        test_step = 1;
        break;
    case 1:
        if (!play->shown || !live.frame) break;
        if (!since) since = now;
        if (now - since < 1000000 || !test_capture("spell-0-before.png")) break;
        calm = fx_hue(0, 120, 20, 0.2, 0.8);
        require_test(trail.count < 20 && beam.count < 20, "nothing before the click");
        post(152, 1, live.w / 2.0f, live.h * 0.42f);
        since = now;
        test_step = 2;
        break;
    case 2:
        if (fx_hue(2, 200, 50, 0.3, 0.7) < 150 || !test_capture("spell-1-particles.png")) break;
        g_print("effects: a click, and 40 particles\n");
        test_step = 3;
        break;
    case 3:
        if (trail.count < 300 || beam.count < 60 || fx_hue(0, 120, 20, 0.2, 0.8) < calm + 1000) break;
        if (!test_capture("spell-2-all.png")) break;
        g_print("effects: a light, a beam and a trail on a part that moves\n");
        since = now;
        test_step = 4;
        break;
    case 4:
        if (now - since < 600000 || !test_capture("spell-3-moved.png")) break;
        test_step = 5;
        break;
    case 5:
        if (!in_output("spell over")) break;
        if (trail.count > 20 || beam.count > 20 || fx_hue(0, 120, 20, 0.2, 0.8) > calm + 100) break;
        if (!test_capture("spell-4-after.png")) break;
        g_print("effects: all of it destroyed\n");
        require_test(!in_output("enter"), "the pointer is elsewhere");
        bs_gui_point(60, 80);
        test_step = 6;
        break;
    case 6:
        if (spot_of(bs_gui_layer(), 40, 200, 60).count < 1000 || !test_capture("spell-5-hover.png")) break;
        bs_gui_point(live.w / 2.0, 80);
        test_step = 7;
        break;
    case 7:
        if (spot_of(bs_gui_layer(), 200, 40, 60).count < 1000) break;
        require_test(in_output("leave"), "MouseLeave");
        g_print("effects: a button under the pointer, and no more\n");
        fx_press(GDK_KEY_x);
        since = now;
        test_step = 8;
        break;
    case 8:
        // It lasts a second: a busy machine can miss one, never three.
        if (now - since > 4000000 && blasts < 2) {
            blasts++;
            fx_press(GDK_KEY_x);
            since = now;
        }
        if (fx_hue(2, 200, 50, 0.3, 0.7) < 1500 || now - since < 150000 || !test_capture("spell-6-explosion.png")) break;
        require_test(in_output("dummy died"), "the explosion kills");
        test_step = 9;
        break;
    case 9:
        if (!in_output("boom over") || fx_hue(2, 200, 50, 0.3, 0.7) > 150) break;
        g_print("effects: an explosion\n");
        fx_press(GDK_KEY_c);
        since = now;
        test_step = 11;
        break;
    case 11: // the sun in front
        if (now - since < 1500000 || !test_capture("spell-7-sharp.png")) break;
        sharp = fx_edges();
        light = fx_light();
        require_test(sharp > 300, "sharp borders");
        fx_press(GDK_KEY_b);
        test_step = 12;
        break;
    case 12:
        if (fx_edges() > sharp / 4 || !test_capture("spell-8-blur.png")) break;
        fx_press(GDK_KEY_b);
        test_step = 13;
        break;
    case 13:
        if (fx_edges() < sharp * 0.95) break;
        g_print("effects: BlurEffect, and no more\n");
        fx_press(GDK_KEY_n);
        test_step = 14;
        break;
    case 14:
        if (fx_edges() > sharp * 0.8 || !test_capture("spell-9-focus.png")) break;
        fx_press(GDK_KEY_n);
        test_step = 15;
        break;
    case 15:
        if (fx_edges() < sharp * 0.95) break;
        g_print("effects: DepthOfFieldEffect, and no more\n");
        fx_press(GDK_KEY_m);
        test_step = 16;
        break;
    case 16:
        if (fx_light() < light + 2 || !test_capture("spell-9-rays.png")) break;
        fx_press(GDK_KEY_m);
        test_step = 17;
        break;
    case 17:
        if (fabs(fx_light() - light) > 0.5) break;
        g_print("effects: SunRaysEffect, and no more\n");
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 10;
        break;
    case 10:
        if (live_on || mode) break;
        g_print("Effects OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}
