// SPDX-License-Identifier: GPL-3.0-only
// BillboardGui and SurfaceGui in the edited place and in a play, for
// tests/studio_boards.sh, which writes the game. Colours say what is seen.
void bs_gui_point(double x, double y);
typedef struct { int count; double x, y, red; } Spot; // the middle, from 0 to 1

static Spot spot_of(cairo_surface_t *picture, int r, int g, int b) {
    Spot s = {0, 0, 0, 0};
    if (!picture) return s;
    int w = cairo_image_surface_get_width(picture), h = cairo_image_surface_get_height(picture);
    size_t stride = (size_t)cairo_image_surface_get_stride(picture);
    const uint8_t *p = cairo_image_surface_get_data(picture);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const uint8_t *c = p + (size_t)y * stride + (size_t)x * 4;
            if (abs(c[2] - r) > 30 || abs(c[1] - g) > 30 || abs(c[0] - b) > 30) continue;
            s.count++; s.red += c[2]; s.x += x; s.y += y;
        }
    if (s.count) { s.red /= s.count; s.x = s.x / s.count / w; s.y = s.y / s.count / h; }
    return s;
}
static void point_at(Spot s) { bs_gui_point(s.x * live.w, s.y * live.h); }
static cairo_surface_t *full_picture(FullView *v) {
    return v->shown && v->memory ? cairo_image_surface_create_for_data(v->memory + (size_t)FULL_PIXELS * 4 * (size_t)(1 - v->slot), CAIRO_FORMAT_RGB24, v->w, v->h, v->w * 4) : NULL;
}
static bool play_click(Spot s) {
    if (s.count < 30) return false;
    post(152, 1, (float)(s.x * live.w), (float)(s.y * live.h));
    return true;
}
#define BOARD_GREEN 40, 180, 90 // the button of the shop
#define BOARD_YELLOW 250, 235, 40 // an ImageLabel, read from its file
#define BOARD_FIRST 0, 210, 220  // the start of a list, then its end
#define BOARD_LAST 0, 0, 250
#define BOARD_PINK 240, 50, 170  // the title, once sold
#define BOARD_VIOLET 150, 60, 230 // over the head of the player
#define BOARD_ORANGE 230, 138, 0 // in PlayerGui, over a copied pet
static gboolean boards_step(gpointer data) {
    (void)data;
    static int wait;
    static gint64 since;
    static Spot button;
    gint64 now = g_get_monotonic_time();
    if (wait == 1400) test_capture("boards-stuck.png");
    require_test(++wait < 1500, "boards test timeout");
    int before = test_step;
    FullView *edit = &full[FULL_EDIT], *play = &full[FULL_PLAY];
    switch (test_step) {
    case 0: {
        if (!bs_binary_current() || !project_view || !edit->shown || edit->drawing) break;
        cairo_surface_t *picture = full_picture(edit);
        bool seen = spot_of(picture, BOARD_GREEN).count > 30 && spot_of(picture, BOARD_YELLOW).count > 30;
        cairo_surface_destroy(picture);
        if (!seen) break;
        if (!test_capture("boards-edit.png")) break;
        g_print("boards: edited place\n");
        test_click(13);
        test_step = 1;
        break;
    }
    case 1: {
        if (!play->shown || spot_of(live.frame, BOARD_GREEN).count < 30 || spot_of(live.frame, BOARD_YELLOW).count < 30) break;
        if (spot_of(live.frame, BOARD_VIOLET).count < 30 || spot_of(live.frame, BOARD_ORANGE).count < 30) break;
        if (!since) since = now;
        if (now - since < 500000) break;
        require_test(spot_of(live.frame, BOARD_PINK).count < 30, "nothing is sold yet");
        if (!test_capture("boards-play.png")) break;
        g_print("boards: play\n");
        button = spot_of(live.frame, BOARD_GREEN);
        point_at(button);
        test_step = 8;
        break;
    }
    case 8: // the mark makes the button lighter
        if (spot_of(live.frame, BOARD_GREEN).red < button.red + 12) break;
        if (!test_capture("boards-pointer.png")) break;
        bs_gui_point(-1, -1);
        test_step = 9;
        break;
    case 9: {
        if (fabs(spot_of(live.frame, BOARD_GREEN).red - button.red) > 3) break;
        g_print("boards: the button under the pointer is marked\n");
        Spot first = spot_of(live.frame, BOARD_FIRST);
        require_test(first.count > 30 && spot_of(live.frame, BOARD_LAST).count < 30, "the start of the list");
        point_at(first);
        since = now;
        test_step = 10;
        break;
    }
    case 10:
        if (now - since < 500000) break; // the window knows what is there
        post(153, 0, 0, -10);
        test_step = 11;
        break;
    case 11: {
        if (spot_of(live.frame, BOARD_LAST).count < 30 || spot_of(live.frame, BOARD_FIRST).count > 30) break;
        Spot still = spot_of(live.frame, BOARD_GREEN);
        require_test(fabs(still.x - button.x) < 0.005 && fabs(still.y - button.y) < 0.005, "the camera stays");
        if (!test_capture("boards-list.png")) break;
        g_print("boards: the wheel turns a list, not the camera\n");
        bs_gui_point(-1, -1);
        require_test(play_click(spot_of(live.frame, BOARD_GREEN)), "the button is there");
        test_step = 2;
        break;
    }
    case 2:
        if (!in_output("sold 1") || spot_of(live.frame, BOARD_PINK).count < 30) break;
        if (!test_capture("boards-sold.png")) break;
        g_print("boards: a click reached the script, and the script changed the board\n");
        // The script now hides half of the button behind glass.
        since = now;
        test_step = 3;
        break;
    case 3:
        if (now - since < 700000) break;
        require_test(play_click(spot_of(live.frame, BOARD_GREEN)), "the button behind glass");
        test_step = 4;
        break;
    case 4:
        if (!in_output("glass touched")) break;
        require_test(!in_output("sold 2"), "what is in front takes the click");
        if (!test_capture("boards-hidden.png")) break;
        g_print("boards: what is in front takes the click\n");
        // The boxes, then a new program: it is told every board again.
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 6;
        break;
    case 6:
        if (play->shown || play->child) break;
        g_signal_emit_by_name(full_choice, "clicked");
        test_step = 7;
        break;
    case 7:
        if (!play->shown || spot_of(live.frame, BOARD_PINK).count < 30 || spot_of(live.frame, BOARD_VIOLET).count < 30 ||
            spot_of(live.frame, BOARD_ORANGE).count < 30) break;
        if (!test_capture("boards-again.png")) break;
        g_print("boards: shown again by a new program\n");
        require_test(live_pressed(GDK_KEY_Escape, 0), "Escape");
        test_step = 5;
        break;
    case 5:
        if (live_on || mode) break;
        g_print("Boards OK\n"); fflush(stdout);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    if (test_step != before) wait = 0;
    return G_SOURCE_CONTINUE;
}
