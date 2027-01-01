// SPDX-License-Identifier: GPL-3.0-only
static bool capture_only;
void bs_capture_only(void) { capture_only=true; }
// --self-test only. Drive the GTK controls through their normal event handlers.
#include <stdlib.h>

static int test_step, initial_count, camera_step;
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

static bool test_capture(const char *file) {
    g_autofree char *path = g_build_filename(test_dir, file, NULL);
    // A just-resized GTK stack may have no committed render node yet: it comes
    // with the next frame, which a busy machine can hold back for a while.
    static gint64 first;
    if (bs_snapshot(win,path)) { first=0; return true; }
    if (!first) first = g_get_monotonic_time();
    require_test(g_get_monotonic_time()-first < 5000000,file);
    return false;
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

static GtkWidget *test_find(GtkWidget *parent,const char *label) {
    if(GTK_IS_BUTTON(parent) && !g_strcmp0(gtk_button_get_label(GTK_BUTTON(parent)),label))
        return parent;
    for(GtkWidget *w=gtk_widget_get_first_child(parent);w;w=gtk_widget_get_next_sibling(w)) {
        GtkWidget *hit=test_find(w,label);
        if(hit) return hit;
    }
    return NULL;
}
static GtkWindow *test_child(GtkWindow *parent) {
    GListModel *windows=gtk_window_get_toplevels();
    for(guint i=0;i<g_list_model_get_n_items(windows);i++) {
        GtkWindow *w=g_list_model_get_item(windows,i);
        if(gtk_window_get_transient_for(w)==parent && gtk_widget_get_mapped(GTK_WIDGET(w))) return w;
        g_object_unref(w);
    }
    return NULL;
}
// Synthetic one-Workspace snapshot only. The test never enters a key.
static void test_binary(bool place) {
    static const char data[] =
        "<roblox!\x89\xff\r\n\x1a\n\0\0" "\1\0\0\0\1\0\0\0" "\0\0\0\0\0\0\0\0"
        "INST\0\0\0\0\x1b\0\0\0\0\0\0\0" "\0\0\0\0\x09\0\0\0Workspace\1\1\0\0\0\0\0\0\0\1"
        "PRNT\0\0\0\0\x0d\0\0\0\0\0\0\0" "\0\1\0\0\0\0\0\0\0\0\0\0\1"
        "END\0\0\0\0\0\x09\0\0\0\0\0\0\0</roblox>";
    g_autofree char *path=g_build_filename(test_dir,place?"test.rbxl":"model.rbxm",NULL);
    extern bool bs_save_copy(const uint8_t*,size_t,const uint8_t*,size_t);
    require_test(bs_save_copy((const uint8_t*)path,strlen(path),(const uint8_t*)data,sizeof(data)-1),
                 "prepare synthetic binary");
    bs_path(40,path);
}
static gboolean exercise_step(gpointer data) {
    (void)data;
    if (capture_only && test_step>=1) {
        const char *names[]={"Home","Model","Avatar","UI","Script","Plugins"};
        if(test_step<6) {
            const char *name=names[test_step];
            require_test(!g_strcmp0(gtk_stack_get_visible_child_name(GTK_STACK(ribbons)),name),"selected ribbon tab");
            g_autofree char *file=g_strdup_printf("ribbon-%s.png",name);
            if(!test_capture(file)) return G_SOURCE_CONTINUE;
            ++test_step;
            if(test_step<6) {
                g_signal_emit_by_name(tabs[test_step],"clicked");
                return G_SOURCE_CONTINUE;
            }
        }
        g_print("Capture: %s\n",test_dir);
        g_clear_pointer(&test_file,g_free);
        g_clear_pointer(&test_dir,g_free);
        post(91,0,0,0);
        return G_SOURCE_REMOVE;
    }
    // Exercise Photo on the initial Sky Islands scene, before the editing
    // tests replace it. A capture-only comparison must not open another window.
    static unsigned photo_step, attempts;
    if (!capture_only && photo_step<3) {
        require_test(++attempts<=180,"Blood Photo time budget");
        if (!gtk_widget_get_mapped(canvas) || gtk_widget_get_width(canvas)<=0)
            return G_SOURCE_CONTINUE;
        if (!photo_step) {
            initial_count=count_parts(NULL);
            g_signal_emit_by_name(tabs[5],"clicked");
            photo_step++;
            return G_SOURCE_CONTINUE;
        }
        if (photo_step==1) {
            require_test(gtk_widget_get_mapped(buttons[96]),"Plugins shows Blood Photo");
            test_click(96);
            photo_step++;
            return G_SOURCE_CONTINUE;
        }
        require_test(photo.window && !page,"Blood Photo opened from scene");
        if (photo.test_step==3 && photo.output && !photo.child && !photo.debounce) {
            g_autofree char *path=g_build_filename(test_dir,"photo-panel.png",NULL);
            if (!bs_snapshot(photo.window,path)) return G_SOURCE_CONTINUE;
        }
        int result=photo_test(test_dir);
        require_test(result>=0,"Blood Photo render and exclusive export");
        if (!result) return G_SOURCE_CONTINUE;
        require_test(!photo.window && count_parts(NULL)==initial_count && count_parts("Départ")==1,
                     "Blood Photo preserves the scene");
        g_signal_emit_by_name(tabs[0],"clicked");
        photo_step++;
        return G_SOURCE_CONTINUE;
    }
    switch (++test_step) {
    case 1:
        require_test(gtk_widget_get_mapped(canvas) && gtk_widget_get_width(canvas) > 0,
                     "scene presented");
        initial_count = count_parts(NULL);
        if(!test_capture("editor.png")) { --test_step; return G_SOURCE_CONTINUE; }
        if (capture_only) {
            require_test(tab_count==6,"six ribbon tabs");
            g_signal_emit_by_name(tabs[1],"clicked");
            break;
        }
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
        if (camera_step==0) {
            gtk_editable_set_text(GTK_EDITABLE(entries[0]),"Unapplied");
            gtk_widget_grab_focus(canvas);
            require_test(pressed(NULL,GDK_KEY_f,0,0,NULL),"F in editable viewport");
        } else {
            require_test(!strcmp(gtk_editable_get_text(GTK_EDITABLE(entries[0])),"Unapplied") &&
                         count_parts("TestPart")==1,"camera preserves Properties draft");
            if (camera_step==1) {
                require_test(strstr(gtk_label_get_text(GTK_LABEL(hints)),"Camera 12.5, 7.7, -3.3")!=NULL,
                             "F frames the selected volume");
                post(35,3,200,100);
                post(36,0,-90,-45);
                post(37,0,-360,-180);
            } else if (camera_step==2) {
                require_test(strstr(gtk_label_get_text(GTK_LABEL(hints)),"Camera 17.7, 4.0, -7.0")!=NULL,
                             "right drag orbits around focused selection");
                post(38,1,0,1);
            } else if (camera_step==3) {
                require_test(strstr(gtk_label_get_text(GTK_LABEL(hints)),"Camera 17.5, 4.0, -7.0")!=NULL,
                             "fine wheel moves 0.2 studs along the orbit radius");
                test_click(20);
            } else {
                gtk_editable_set_text(GTK_EDITABLE(entries[0]),"TestPart");
                test_click(10);
                break;
            }
        }
        ++camera_step;
        --test_step;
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
        if(!test_capture("script.png")) { --test_step; return G_SOURCE_CONTINUE; }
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
        require_test(!gtk_widget_is_sensitive(buttons[29]),"no publish during play");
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
        if(!test_capture("play.png")) { --test_step; return G_SOURCE_CONTINUE; }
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
        test_click(7);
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
        require_test(tab_count==6,"six tabs");
        for (int i=0;i<6;i++) {
            g_signal_emit_by_name(tabs[i],"clicked");
            require_test(!g_strcmp0(gtk_stack_get_visible_child_name(GTK_STACK(ribbons)),
                                    gtk_button_get_label(GTK_BUTTON(tabs[i]))),"switch tab");
        }
        for (int i=0;i<4;i++) {
            test_click(60+i);
            require_test(!shown(side[i]),"hide dock");
        }
        test_click(67);
        for (int i=0;i<4;i++) require_test(shown(side[i]),"restore dock");
        gtk_editable_set_text(GTK_EDITABLE(find),"Base");
        require_test(shown(rows) && shown(gtk_widget_get_first_child(rows)),"Explorer search");
        gtk_editable_set_text(GTK_EDITABLE(find),"Missing");
        require_test(!shown(gtk_widget_get_first_child(rows)),"Explorer nonmatch");
        gtk_editable_set_text(GTK_EDITABLE(find),"Main");
        require_test(shown(bars[5]) && !shown(workspace_button),"Explorer script search");
        gtk_editable_set_text(GTK_EDITABLE(find),"");
        test_click(30);
        test_click(31);
        break;
    case 24:
        require_test(tool==31 && gtk_widget_has_css_class(buttons[30],"active"),"Rotate and Snap");
        test_click(46);
        break;
    case 25:
        test_click(47);
        break;
    case 26:
        require_test(count_parts(NULL)==2,"paste");
        test_click(4);
        break;
    case 27:
        require_test(count_parts(NULL)==1,"undo paste");
        test_click(70);
        break;
    case 28:
        require_test(page && shown(script_query),"script find");
        gtk_editable_set_text(GTK_EDITABLE(script_query),"Vector3");
        g_signal_emit_by_name(script_query,"activate");
        require_test(gtk_text_buffer_get_has_selection(buffer),"select found text");
        test_click(82);
        break;
    case 29:
        require_test(!page && !shown(bars[2]),"close script tab");
        require_test(pressed(NULL,GDK_KEY_p,0,GDK_ALT_MASK,NULL),"Alt+P");
        break;
    case 30: {
        GListModel *windows=gtk_window_get_toplevels();
        gboolean dismissed=FALSE;
        for(guint i=0;i<g_list_model_get_n_items(windows);i++) {
            g_autoptr(GtkWindow) w=g_list_model_get_item(windows,i);
            if(!g_strcmp0(gtk_window_get_title(w),"Roblox Open Cloud")) {
                require_test(gtk_window_get_modal(w) && gtk_window_get_transient_for(w)==win,
                             "review is modal");
                gtk_window_close(w);
                dismissed=TRUE;
                break;
            }
        }
        require_test(dismissed,"cancel publication without input");
        break;
    }
    case 31:
        require_test(count_parts(NULL)==1 && mode==0,"dismissal preserved scene");
        test_binary(true);
        break;
    case 32: {
        require_test(binary_dock && gtk_widget_get_mapped(binary_dock) &&
                     gtk_stack_get_visible_child(GTK_STACK(stack))==canvas &&
                     gtk_widget_get_root(binary_dock)==GTK_ROOT(win),"binary dock in main viewport");
        require_test(!gtk_widget_is_sensitive(test_bar) &&
                     !gtk_widget_is_sensitive(menu_strip) &&
                     !gtk_widget_is_sensitive(ribbon_view) &&
                     !pressed(NULL,GDK_KEY_p,0,GDK_ALT_MASK,NULL) &&
                     !pressed(NULL,GDK_KEY_F5,0,0,NULL),"binary isolates Play and editable publish");
        require_test(test_find(binary_bar,"Save exact copy…")!=NULL,"untouched place copy available");
        GtkWidget *b=test_find(binary_bar,"Publish .rbxl…");
        require_test(b!=NULL,"binary upload available");
        g_signal_emit_by_name(b,"clicked");
        break;
    }
    case 33: {
        g_autoptr(GtkWindow) review=test_child(win);
        require_test(binary_dock && review && gtk_window_get_modal(review) &&
                     !g_strcmp0(gtk_window_get_title(review),"Roblox Open Cloud"),
                     "binary upload confirmation");
        gtk_window_close(review);
        require_test(pressed(NULL,GDK_KEY_w,0,GDK_CONTROL_MASK,NULL) && !binary_dock,
                     "Ctrl+W closes the binary only");
        test_binary(false);
        break;
    }
    case 34: {
        require_test(binary_dock && !test_find(binary_bar,"Publish .rbxl…") &&
                     test_find(binary_bar,"Save exact copy…"),"local model copy only");
        require_test(pressed(NULL,GDK_KEY_Escape,0,0,NULL) && !binary_dock &&
                     gtk_widget_is_sensitive(test_bar) && gtk_widget_is_sensitive(menu_strip) &&
                     gtk_widget_is_sensitive(ribbon_view) &&
                     gtk_stack_get_visible_child(GTK_STACK(dock_pages))==split[3],
                     "restore the editable document");
        break;
    }
    case 35:
        require_test(count_parts("Baseplate")==1 && strstr(gtk_label_get_text(GTK_LABEL(title)),"•"),
                     "inspecting two binaries preserved unsaved document");
        test_click(87);
        break;
    case 36: {
        require_test(bs_account_visible(), "File > Account opened the Roblox profile popover");
        require_test(count_parts("Baseplate")==1 && strstr(gtk_label_get_text(GTK_LABEL(title)),"•"),
                     "opening the account preserved the unsaved scene");
        GtkWidget *configure = test_find(profile_button, "Configure…");
        require_test(configure && gtk_widget_get_mapped(configure), "account controls visible");
        g_autofree char *path = g_build_filename(test_dir, "account.png", NULL);
        // Only capture the signed-out card. The setup page may include a configured ID.
        require_test(bs_snapshot_menu(profile_button, path), "account snapshot");
        g_signal_emit_by_name(configure, "clicked");
        break;
    }
    case 37: {
        GtkWidget *save = test_find(profile_button, "Save & sign in");
        GtkWidget *back = test_find(profile_button, "Back");
        require_test(save && back && gtk_widget_get_mapped(save) && gtk_widget_get_mapped(back),
                     "local OAuth setup controls");
        g_signal_emit_by_name(back, "clicked");
        require_test(test_find(profile_button,"Sign in with your browser"),"back to signed out");
        gtk_menu_button_popdown(GTK_MENU_BUTTON(profile_button));
        break;
    }
    case 38:
        require_test(!bs_account_visible(), "account dismissed without signing in");
        test_click(17);
        break;
    case 39: {
        require_test(page && gtk_widget_get_mapped(script),"reopen source before review");
        gtk_text_buffer_set_text(buffer,"-- local draft\n",-1);
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(buffer,&end);
        gtk_text_buffer_begin_user_action(buffer);
        gtk_text_buffer_insert(buffer,&end,"-- épreuve privée\n",-1);
        gtk_text_buffer_end_user_action(buffer);
        require_test(pressed(NULL,GDK_KEY_f,0,GDK_CONTROL_MASK,NULL),"find in local draft");
        break;
    }
    case 40: {
        require_test(query_focused(),"find has focus before inspection");
        gtk_editable_set_text(GTK_EDITABLE(script_query),"épreuve");
        g_signal_emit_by_name(script_query,"activate");
        require_test(gtk_text_buffer_get_has_selection(buffer) &&
                     gtk_text_buffer_get_can_undo(buffer),"draft selection and undo ready");
        g_autofree char *path=g_build_filename(test_dir,"model.rbxm",NULL);
        bs_path(40,path);
        break;
    }
    case 41:
        require_test(binary_dock && page && !gtk_widget_get_mapped(script) &&
                     !shown(bars[2]),"inspection hides the script without closing it");
        require_test(pressed(NULL,GDK_KEY_w,0,GDK_CONTROL_MASK,NULL) && !binary_dock,
                     "Ctrl+W returns to the script");
        break;
    case 42: {
        require_test(page && shown(bars[2]) && gtk_widget_get_mapped(script) && query_focused() &&
                     !strcmp(gtk_editable_get_text(GTK_EDITABLE(script_query)),"épreuve"),
                     "restore the active script search");
        GtkTextIter a,b;
        require_test(gtk_text_buffer_get_selection_bounds(buffer,&a,&b),"restore draft selection");
        g_autofree char *selection=gtk_text_buffer_get_text(buffer,&a,&b,TRUE);
        require_test(!strcmp(selection,"épreuve"),"restore selected characters");
        gtk_text_buffer_get_bounds(buffer,&a,&b);
        g_autofree char *draft=gtk_text_buffer_get_text(buffer,&a,&b,TRUE);
        require_test(!strcmp(draft,"-- local draft\n-- épreuve privée\n") &&
                     gtk_text_buffer_get_can_undo(buffer),"restore unsaved script and undo stack");
        request(4);
        gtk_text_buffer_get_bounds(buffer,&a,&b);
        g_autofree char *original=gtk_text_buffer_get_text(buffer,&a,&b,TRUE);
        require_test(!strcmp(original,"-- local draft\n"),"undo after binary review");
        break;
    }
    case 43:
        // The script editor still contains a draft. Never replace it with an NPC.
        post(59,0,0,0);
        break;
    case 44: {
        GtkTextIter a,b;
        gtk_text_buffer_get_bounds(buffer,&a,&b);
        g_autofree char *draft=gtk_text_buffer_get_text(buffer,&a,&b,TRUE);
        require_test(!strcmp(draft,"-- local draft\n"),"NPC preserves user edits");
        gtk_text_buffer_set_text(buffer,"",-1);
        post(59,0,0,0);
        break;
    }
    case 45: {
        GtkTextIter a,b;
        gtk_text_buffer_get_bounds(buffer,&a,&b);
        g_autofree char *source=gtk_text_buffer_get_text(buffer,&a,&b,TRUE);
        require_test(page && strstr(source,"CreateHumanoidModelFromDescriptionAsync") &&
                     gtk_text_buffer_get_can_undo(buffer),"R15 script inserted as one edit");
        request(4);
        require_test(!gtk_text_buffer_get_char_count(buffer),"undo R15 insertion");
        request(5);
        require_test(gtk_text_buffer_get_char_count(buffer)>0,"redo R15 insertion");
        test_click(16);
        break;
    }
    case 46:
        require_test(!page && buttons[49] && gtk_widget_is_sensitive(buttons[49]),"Character enabled");
        test_click(68);
        test_click(57);
        break;
    case 47:
        require_test(count_parts("SpawnLocation")==1 &&
            strstr(gtk_label_get_text(GTK_LABEL(origin)),"SpawnLocation"),"spawn selected");
        gtk_editable_set_text(GTK_EDITABLE(entries[0]),"Start");
        test_click(18);
        break;
    case 48:
        require_test(count_parts("Start")==1,"typed spawn rename");
        gtk_editable_set_text(GTK_EDITABLE(find),"SpawnLocation");
        require_test(shown(gtk_widget_get_last_child(rows)) &&
                     !shown(gtk_widget_get_first_child(rows)),"Explorer matches a renamed class");
        gtk_editable_set_text(GTK_EDITABLE(find),"");
        test_click(58);
        break;
    case 49:
        require_test(count_parts("Seat")==1 &&
            strstr(gtk_label_get_text(GTK_LABEL(origin)),"Seat"),"seat selected");
        gtk_editable_set_text(GTK_EDITABLE(entries[1]),"6");
        gtk_editable_set_text(GTK_EDITABLE(entries[2]),"0.5");
        test_click(18);
        break;
    case 50: {
        g_autofree char *path=g_build_filename(test_dir,"objects.rbxlx",NULL);
        bs_path(41,path);
        break;
    }
    case 51: {
        g_autofree char *path=g_build_filename(test_dir,"objects.rbxlx",NULL);
        g_autofree char *xml=NULL;
        require_test(g_file_get_contents(path,&xml,NULL,NULL) &&
                     strstr(xml,"class=\"SpawnLocation\"") && strstr(xml,"class=\"Seat\"") &&
                     strstr(xml,"CreateHumanoidModelFromDescriptionAsync"),"mixed export");
        bs_path(40,path);
        break;
    }
    case 52:
        require_test(count_parts("Start")==1 && count_parts("Seat")==1 &&
                     !strstr(gtk_label_get_text(GTK_LABEL(title)),"•"),"typed scene reopens");
        test_click(13);
        break;
    case 53:
        require_test(mode==1 && !gtk_widget_is_sensitive(buttons[49]) &&
                     !gtk_widget_is_sensitive(buttons[57]) && !gtk_widget_is_sensitive(buttons[58]),
                     "character and typed insertions disabled in Play");
        require_test(strstr(gtk_label_get_text(GTK_LABEL(message)),"R15 preview requires Roblox Studio"),
                     "offline Play never claims to run the R15 API");
        test_click(15);
        break;
    case 54:
        require_test(!mode && count_parts("Start")==1 && count_parts("Seat")==1,
                     "Play preserved both types");
        test_click(50);
        break;
    case 55: {
        require_test(fitting_win && gtk_widget_get_mapped(GTK_WIDGET(fitting_win)), "Avatar Settings");
        gtk_check_button_set_active(GTK_CHECK_BUTTON(fit_consent),TRUE);
        require_test(!gtk_widget_is_sensitive(fit_export), "never overwrite Main");
        require_test(!fit_number("1;warn(1)") && !fit_number("9007199254740992"), "numeric ID bounds");
        gtk_drop_down_set_selected(GTK_DROP_DOWN(fit_type),6);
        gtk_editable_set_text(GTK_EDITABLE(fit_asset),"2468");
        fit_action(NULL,GINT_TO_POINTER(1));
        require_test(staged.ids[6]==2468 && !gtk_check_button_get_active(GTK_CHECK_BUTTON(fit_consent)),
                     "local try-on clears export consent");
        g_signal_emit_by_name(fit_apply,"clicked");
        break;
    }
    case 56:
        require_test(!fitting_win && !mode && worn.ids[6]==2468 &&
            !strstr(gtk_label_get_text(GTK_LABEL(title)),"•"),"try-on neither runs Main nor edits a place");
        require_test(pressed(NULL,GDK_KEY_F7,0,0,NULL),"start two-player test");
        break;
    case 57:
        require_test(mode==1 && duo_mode && !gtk_widget_is_sensitive(buttons[95]) &&
            !gtk_widget_is_sensitive(buttons[50]),"two local players start together");
        gtk_widget_grab_focus(canvas);
        require_test(pressed(NULL,GDK_KEY_z,0,0,NULL) && pressed(NULL,GDK_KEY_Left,0,0,NULL) &&
            pressed(NULL,GDK_KEY_Return,0,0,NULL) && keys==(1|128|512),"independent inputs");
        released(NULL,GDK_KEY_Left,0,0,NULL);
        require_test(keys==(1|512),"independent key release");
        test_click(14);
        break;
    case 58:
        require_test(mode==2 && !keys && duo_mode,"pause clears input");
        test_click(13);
        break;
    case 59:
        require_test(mode==1 && duo_mode && !keys,"resume both players");
        require_test(pressed(NULL,GDK_KEY_F5,0,GDK_SHIFT_MASK,NULL),"stop local test");
        break;
    case 60:
        require_test(!mode && !duo_mode && key_bit(GDK_KEY_Up)==1 &&
            count_parts("Start")==1 && count_parts("Seat")==1,"stop restores solo and scene");
        gtk_text_buffer_set_text(buffer,"",-1);
        test_click(50);
        break;
    case 61: {
        require_test(fitting_win && staged.ids[6]==2468 && !gtk_widget_is_sensitive(fit_export),
                     "reopen without implicit export");
        // Exercise the real asynchronous response handler with a synthetic
        // profile, no account, internet access or external asset downloads.
        fitting_job=g_cancellable_new();
        g_autoptr(GTask) fixture=g_task_new(NULL,fitting_job,NULL,NULL);
        BsWardrobeResult *profile=g_new0(BsWardrobeResult,1);
        profile->has_colors=TRUE;
        profile->rgb[0]=0x123456;
        profile->items[0]=(BsWardrobeItem){123,8,"Mock hat"};
        profile->count=1;
        g_task_return_pointer(fixture,profile,g_free);
        fit_load(NULL,G_ASYNC_RESULT(fixture),g_strdup("789"));
        require_test(staged.ids[0]==123 && staged.colors[0]==0x123456 && !staged.override[0],
                     "read-only avatar metadata");
        fitting_job=g_cancellable_new();
        g_autoptr(GTask) catalog=g_task_new(NULL,fitting_job,NULL,NULL);
        BsWardrobeResult *page_data=g_new0(BsWardrobeResult,1);
        page_data->items[0]=(BsWardrobeItem){2468,46,"Mock pack"};
        page_data->count=1;
        g_task_return_pointer(catalog,page_data,g_free);
        fit_load(NULL,G_ASYNC_RESULT(catalog),NULL);
        GtkWidget *row=gtk_widget_get_first_child(fit_results);
        require_test(row!=NULL,"catalog row");
        g_signal_emit_by_name(gtk_widget_get_last_child(row),"clicked");
        gtk_check_button_set_active(GTK_CHECK_BUTTON(fit_consent),TRUE);
        require_test(gtk_widget_is_sensitive(fit_export),"explicit consent on empty Main");
        g_signal_emit_by_name(fit_export,"clicked");
        break;
    }
    case 62: {
        GtkTextIter a,b;
        gtk_text_buffer_get_bounds(buffer,&a,&b);
        g_autofree char *source=gtk_text_buffer_get_text(buffer,&a,&b,TRUE);
        require_test(page && strstr(source,"GetHumanoidDescriptionFromUserIdAsync(789)") &&
                     strstr(source,"description.BackAccessory = \"2468\"") && !strstr(source,"HatAccessory") &&
                     !strstr(source,"Mock"),"profile with explicit override only");
        test_click(13);
        break;
    }
    case 63:
        require_test(mode==1 && !duo_mode &&
                     strstr(gtk_label_get_text(GTK_LABEL(message)),"R15 preview requires Roblox Studio"),
                     "generated guide compiles in the Luau VM and stops before Roblox services");
        test_click(15);
        break;
    case 64:
        require_test(!mode && worn.ids[6]==2468 && !worn.user, "export leaves local outfit intact");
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
