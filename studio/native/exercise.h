// SPDX-License-Identifier: GPL-3.0-only
// --self-test only. Drive the GTK controls through their normal event handlers.
#include <stdlib.h>

static int test_step, initial_count;
static char *test_dir, *test_file;
static const char test_source[] =
    "local part = workspace:FindFirstChild(\"TestPart\")\n"
    "assert(part.Size.X == 4 and part.Size.Z == 2)\n"
    "part.Position += Vector3.new(0, 3, 0)\n"
    "part.Color = Color3.fromRGB(240, 86, 91)\n"
    "local score = 7\n"
    "if score < 10 then\n"
    "    print(\"Arrivée & départ\", score)\n"
    "end\n";

static void require_test(bool ok, const char *check) {
    if (!ok) {
        g_printerr("BloodStudio self-test failed at step %d (%s)\n", test_step, check);
        exit(EXIT_FAILURE);
    }
}

static void test_click(int id) {
    require_test(buttons[id] && gtk_widget_is_sensitive(buttons[id]), "button enabled");
    g_signal_emit_by_name(buttons[id], "clicked");
}

static void test_capture(const char *file) {
    g_autofree char *path = g_build_filename(test_dir, file, NULL);
    require_test(bs_snapshot(win, path), file);
}

static int count_parts(const char *name) {
    int count = 0;
    for (GtkWidget *row = gtk_widget_get_first_child(rows); row;
         row = gtk_widget_get_next_sibling(row)) {
        if (!name || g_strcmp0(name, gtk_widget_get_tooltip_text(row)) == 0)
            count++;
    }
    return count;
}

static void test_saved_part(void) {
    g_autofree char *xml = NULL;
    require_test(g_file_get_contents(test_file, &xml, NULL, NULL), "read saved copy");
    const char *part = strstr(xml, ">TestPart</string>");
    const char *end = part ? strstr(part, "</Item>") : NULL;
    require_test(end && g_strstr_len(part, end - part, ">4283212794</Color3uint8>"),
                 "blue swatch on saved TestPart");
    const char *xyz = g_strstr_len(part, end - part, "<CoordinateFrame");
    const char *axis[] = {"<X>", "<Y>", "<Z>"};
    const double position[] = {12.5, 4, -7};
    for (int i = 0; i < 3; i++) {
        const char *start = xyz ? g_strstr_len(xyz, end - xyz, axis[i]) : NULL;
        require_test(start && g_ascii_strtod(start + 3, NULL) == position[i], "saved position");
    }
}

static gboolean exercise_step(gpointer data) {
    (void)data;
    switch (++test_step) {
    case 1:
        require_test(gtk_widget_get_mapped(canvas) && gtk_widget_get_width(canvas) > 0,
                     "scene presented");
        initial_count = count_parts(NULL);
        test_capture("editor.png");
        test_click(9);
        break;
    case 2:
        require_test(count_parts(NULL) == initial_count + 1, "insert Part");
        gtk_editable_set_text(GTK_EDITABLE(entries[0]), "TestPart");
        gtk_editable_set_text(GTK_EDITABLE(entries[1]), "12.5");
        gtk_editable_set_text(GTK_EDITABLE(entries[2]), "4");
        gtk_editable_set_text(GTK_EDITABLE(entries[3]), "-7");
        test_click(18);
        break;
    case 3:
        require_test(count_parts("TestPart") == 1, "apply properties");
        test_click(25);
        test_click(28);
        break;
    case 4:
        require_test(g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[4])),NULL)==2 &&
                     g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[6])),NULL)==4,
                     "rotate by a quarter turn");
        test_click(10);
        break;
    case 5:
        require_test(count_parts(NULL) == initial_count + 2, "duplicate");
        test_click(11);
        break;
    case 6:
        require_test(count_parts(NULL) == initial_count + 1, "delete");
        test_click(4);
        break;
    case 7:
        require_test(count_parts(NULL) == initial_count + 2, "undo");
        test_click(5);
        break;
    case 8:
        require_test(count_parts(NULL) == initial_count + 1, "redo");
        test_click(17);
        break;
    case 9:
        require_test(gtk_widget_get_mapped(script), "Luau page");
        gtk_text_buffer_set_text(buffer, test_source, -1);
        break;
    case 10:
        test_capture("script.png");
        bs_path(41, test_file);
        break;
    case 11:
        test_saved_part();
        test_click(1);
        break;
    case 12:
        require_test(count_parts("TestPart") == 0, "fresh document");
        bs_path(40, test_file);
        break;
    case 13: {
        require_test(count_parts("TestPart") == 1, "reopen TestPart");
        uint8_t bytes[sizeof(test_source)];
        require_test(bs_get(7, bytes, sizeof(bytes)) == sizeof(test_source) - 1 &&
                     memcmp(bytes, test_source, sizeof(test_source) - 1) == 0,
                     "Luau UTF-8 round trip");
        test_click(16);
        break;
    }
    case 14: {
        for (GtkWidget *row=gtk_widget_get_first_child(rows);row;row=gtk_widget_get_next_sibling(row)) {
            if (!g_strcmp0(gtk_widget_get_tooltip_text(row),"TestPart"))
                g_signal_emit_by_name(row,"clicked");
        }
        test_click(13);
        break;
    }
    case 15:
        require_test(mode == 1 && timer != 0, "play");
        require_test(strstr(gtk_label_get_text(GTK_LABEL(message)), "Arrivée & départ")!=NULL,
                     "Luau print reached output");
        require_test(g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[2])),NULL)==7,
                     "script moved the selected Part");
        require_test(updates && strstr(updates,"240 86 91"),"Luau changed color");
        // The offscreen compositor has no keyboard seat. Feed the same key
        // mask to the real timer as pressing D on a focused viewport.
        keys = key_bit(GDK_KEY_d);
        require_test(keys != 0, "movement key");
        break;
    case 16:
        released(NULL, GDK_KEY_d, 0, 0, NULL);
        test_click(14);
        break;
    case 17:
        require_test(mode != 0 && !timer, "pause");
        test_capture("play.png");
        test_click(15);
        break;
    case 18:
        require_test(mode == 0 && !timer && count_parts("TestPart") == 1, "stop");
        require_test(g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[2])),NULL)==4,
                     "Stop restored edit state");
        test_saved_part();
        bs_path(41,test_file);
        break;
    case 19:
        require_test(strstr(gtk_label_get_text(GTK_LABEL(message)),"impossible")!=NULL,"no overwrite");
        test_saved_part();
        test_click(1);
        break;
    case 20:
        require_test(count_parts(NULL)==1, "new baseplate");
        // Begin a Shift + drag from the center of the baseplate.
        post(35,11,gtk_widget_get_width(canvas)*0.5f,gtk_widget_get_height(canvas)*0.5f);
        post(36,0,0,-12);
        post(36,0,0,-28);
        post(37,0,0,-48);
        break;
    case 21:
        require_test(g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[2])),NULL)>0,
                     "drag raised the baseplate");
        test_click(4);
        break;
    case 22:
        require_test(g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[2])),NULL)==-0.5,
                     "undo whole drag");
        gtk_text_buffer_set_text(buffer,"workspace.Baseplate.Size = Vector3.new(1, -3, 1)",-1);
        test_click(13);
        break;
    case 23:
        require_test(mode==0 && strstr(gtk_label_get_text(GTK_LABEL(message)),"invalide"),
                     "invalid Luau update rejected");
        require_test(g_ascii_strtod(gtk_editable_get_text(GTK_EDITABLE(entries[5])),NULL)==1,
                     "invalid update preserved size");
        g_print("BloodStudio test: %s\n", test_dir);
        g_clear_pointer(&test_file, g_free);
        g_clear_pointer(&test_dir, g_free);
        post(91, 0, 0, 0);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

void bs_exercise(const uint8_t *folder, size_t len) {
    require_test(folder && len && !memchr(folder, 0, len), "test directory");
    g_autofree char *base = copy_text(folder, len);
    test_dir = g_build_filename(base, "BloodStudio-XXXXXX", NULL);
    require_test(g_mkdtemp(test_dir) != NULL, "create private test directory");
    test_file = g_build_filename(test_dir, "edited.rbxlx", NULL);
    g_timeout_add(170, exercise_step, NULL);
}
