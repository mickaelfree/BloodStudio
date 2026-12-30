// SPDX-License-Identifier: GPL-3.0-only
// --fusion-test runs against the original Sky Islands fixture and the public
// quay model only. The unsaved Luau below must survive import byte for byte.
static const char fusion_source[] = "-- Script à préserver <&>\nerror(\"import must not run this\")\n";

static void fusion_check_script(void) {
    uint8_t bytes[sizeof(fusion_source)];
    require_test(bs_get(7, bytes, sizeof(bytes)) == sizeof(fusion_source)-1 &&
                 !memcmp(bytes, fusion_source, sizeof(fusion_source)-1),
                 "Luau preserved");
}

static gboolean fusion_step(gpointer data) {
    (void)data;
    static int added, attempts;
    ScultaPanel *s = sculta_window ? g_object_get_data(G_OBJECT(sculta_window),"sculta-panel") : NULL;
    switch (++test_step) {
        case 1:
            initial_count = count_parts(NULL);
            require_test(initial_count > 0 && count_parts("Départ")==1,"Sky Islands opened");
            if (!test_capture("scene.png")) { --test_step; break; }
            test_click(13);
            break;
        case 2:
            require_test(mode==1 && timer && updates && *updates,"F5 ran Main");
            require_test(buttons[88] && !gtk_widget_is_sensitive(buttons[88]),"Sculta disabled in Play");
            test_click(15);
            break;
        case 3:
            require_test(mode==0,"Play ended");
            gtk_text_buffer_set_text(buffer,fusion_source,-1);
            test_click(88);
            break;
        case 4: {
            require_test(s && gtk_widget_get_mapped(s->editor),"native Sculta window visible");
            GListModel *files = gtk_drop_down_get_model(GTK_DROP_DOWN(s->picker));
            guint i = gtk_drop_down_get_selected(GTK_DROP_DOWN(s->picker));
            require_test(!g_strcmp0(gtk_string_list_get_string(GTK_STRING_LIST(files),i),"quai.sculta"),
                         "quai.sculta selected");
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->numbers[3]),10.0);
            g_signal_emit_by_name(s->generate,"clicked");
            break;
        }
        case 5: {
            if(s->busy) { require_test(++attempts<100,"generation timeout"); --test_step; break; }
            if(!s->valid) g_printerr("%s\n",gtk_label_get_text(GTK_LABEL(s->notice)));
            require_test(s->valid && gtk_widget_is_sensitive(s->insert),"preview complete");
            g_autofree char *path = g_build_filename(test_dir,"sculta.png",NULL);
            if(!bs_snapshot(s->window,path)) { require_test(++attempts<120,"preview snapshot"); --test_step; break; }
            g_signal_emit_by_name(s->insert,"clicked");
            break;
        }
        case 6:
            added = count_parts(NULL)-initial_count;
            require_test(added==10 && count_parts("Quai")==1,"quay parts inserted");
            fusion_check_script();
            if(!test_capture("insert.png")) { --test_step; break; }
            test_click(4);
            break;
        case 7:
            require_test(count_parts(NULL)==initial_count && !count_parts("Quai"),"group undo");
            fusion_check_script();
            test_click(5);
            break;
        case 8: {
            require_test(count_parts(NULL)==initial_count+added,"group redo");
            fusion_check_script();
            g_autofree char *orbit = g_build_filename(test_dir,"studio_orbit.blood",NULL);
            bs_path(93,orbit);
            break;
        }
        case 9: {
            g_autofree char *orbit = g_build_filename(test_dir,"studio_orbit.blood",NULL);
            g_autofree char *film = NULL;
            require_test(g_file_get_contents(orbit,&film,NULL,NULL) && *film,"Bloodshot source exported");
            require_test(!strstr(film,"import must not run this"),"Bloodshot export excludes Luau");
            fusion_check_script();
            bs_path(41,test_file);
            break;
        }
        case 10: {
            g_autofree char *doc=NULL;
            require_test(g_file_get_contents(test_file,&doc,NULL,NULL),"read back saved document");
            require_test(strstr(doc,">Quai<") && strstr(doc,"<ProtectedString") && strstr(doc,"Script à préserver"),
                         "saved model and script");
            test_click(1);
            break;
        }
        case 11:
            require_test(count_parts("Quai")==0 && count_parts("Baseplate")==1,"new document");
            bs_path(40,test_file);
            break;
        case 12:
            require_test(count_parts(NULL)==initial_count+added && count_parts("Quai")==1,"reopen combined document");
            fusion_check_script();
            test_click(88);
            break;
        case 13:
            require_test(s && s->valid,"previous preview available");
            gtk_text_buffer_set_text(s->source,"broken = box(-1,1,1)",-1);
            require_test(!gtk_widget_is_sensitive(s->insert),"stale preview cannot be inserted");
            g_signal_emit_by_name(s->generate,"clicked");
            break;
        case 14:
            if(s->busy) { require_test(++attempts<200,"bad case timeout"); --test_step; break; }
            require_test(!s->valid && !gtk_widget_is_sensitive(s->insert),"invalid model rejected");
            require_test(count_parts(NULL)==initial_count+added,"bad model did not change scene");
            fusion_check_script();
            gtk_window_close(s->window);
            // The import fixture contains a deliberately unexecutable script.
            // Replace it in memory only, then exercise the actual translator.
            gtk_text_buffer_set_text(buffer,"--!strict\nprint(damage(120,45))\n",-1);
            test_click(94);
            break;
        case 15: {
            require_test(game_win && gtk_widget_is_sensitive(game_insert),"Blood to Luau preview");
            g_autofree char *path = g_build_filename(test_dir,"gameplay.png",NULL);
            if(!bs_snapshot(game_win,path)) { require_test(++attempts<230,"gameplay screenshot"); --test_step; break; }
            gtk_text_buffer_set_text(game_src,"namespace gameplay\npub fn f() -> i32 { return x }",-1);
            require_test(!gtk_widget_is_sensitive(game_insert),"stale Luau disabled");
            g_signal_emit_by_name(game_check,"clicked");
            break;
        }
        case 16: {
            g_autofree char *main=game_text(buffer);
            require_test(!gtk_widget_is_sensitive(game_insert) && !gtk_text_buffer_get_char_count(game_out) &&
                         !strcmp(main,"--!strict\nprint(damage(120,45))\n"),"unknown variable preserves Main");
            gtk_text_buffer_set_text(game_src,"namespace gameplay\npub fn damage(power: i32, armor: i32) -> i32 {\n"
                "    let raw = power - armor\n    if raw < 0 { return 0 } else { return raw }\n}\n",-1);
            g_signal_emit_by_name(game_check,"clicked");
            break;
        }
        case 17:
            require_test(gtk_widget_is_sensitive(game_insert),"valid translation");
            g_signal_emit_by_name(game_insert,"clicked");
            break;
        case 18: {
            g_autofree char *main=game_text(buffer);
            require_test(!game_win && page && g_str_has_prefix(main,"--!strict\n-- BloodStudio gameplay v1 ") &&
                         g_str_has_suffix(main,"print(damage(120,45))\n"),"script retained");
            g_free(test_file);
            test_file=g_build_filename(test_dir,"gameplay.rbxlx",NULL);
            bs_path(41,test_file);
            break;
        }
        case 19:
            require_test(g_file_test(test_file,G_FILE_TEST_IS_REGULAR),"source saved");
            test_click(1);
            break;
        case 20:
            require_test(count_parts(NULL)==1,"temporary scene");
            bs_path(40,test_file);
            break;
        case 21:
            require_test(count_parts(NULL)==initial_count+added,"restored game");
            test_click(94);
            break;
        case 22: {
            require_test(game_win && gtk_widget_is_sensitive(game_insert),"regenerated source");
            g_autofree char *src=game_text(game_src);
            require_test(g_str_has_prefix(src,"namespace gameplay\npub fn damage("),"restored original Blood");
            g_signal_emit_by_name(game_insert,"clicked");
            break;
        }
        case 23: {
            g_autofree char *main=game_text(buffer);
            char *fn=strstr(main,"local function damage(");
            require_test(fn && !strstr(fn+1,"local function damage("),"one generated block");
            test_click(13);
            break;
        }
        case 24:
            require_test(mode==1 && script_status && !strcmp(script_status,"75\n"),"Luau VM damage = 75");
            require_test(!gtk_widget_is_sensitive(buttons[94]) && !gtk_widget_is_sensitive(buttons[56]),"disabled during Play");
            test_click(15);
            break;
        case 25:
            // Keep the existing directive and hand-written call site outside
            // the generated block while replacing its one-function module.
            require_test(!mode,"back from Play");
            {
                g_autofree char *main=game_text(buffer);
                char *call=strstr(main,"print(damage(120,45))");
                require_test(call!=NULL,"original call preserved");
                *call=0;
                g_autofree char *edit=g_strconcat(main,"print(hull_after_volley(400,120,45,3))\n",NULL);
                gtk_text_buffer_set_text(buffer,edit,-1);
            }
            test_click(94);
            break;
        case 26: {
            require_test(game_win && gtk_widget_is_sensitive(game_insert),"reopen translator");
            require_test(gtk_source_buffer_get_language(GTK_SOURCE_BUFFER(game_src))!=NULL,"Blood highlighting");
            g_signal_emit_by_name(game_naval,"clicked");
            require_test(!gtk_widget_is_sensitive(game_insert),"new sample needs a preview");
            g_autofree char *source=game_text(game_src);
            require_test(strstr(source,"pub fn hull_after_volley(")!=NULL,"naval example loaded");
            g_autofree char *copy=g_build_filename(test_dir,"draft.blood",NULL);
            require_test(game_write(copy),"new Blood file");
            gtk_text_buffer_set_text(game_src,"broken",-1);
            require_test(!game_write(copy),"no overwrite");
            game_read(copy);
            g_autofree char *restored=game_text(game_src);
            require_test(!strcmp(restored,source),"Blood file reopened unchanged");
            game_read(test_file);
            g_autofree char *after=game_text(game_src);
            require_test(!strcmp(after,source),"wrong extension preserves draft");
            g_signal_emit_by_name(game_check,"clicked");
            break;
        }
        case 27: {
            require_test(gtk_widget_is_sensitive(game_insert),"naval preview");
            g_autofree char *path=g_build_filename(test_dir,"naval.png",NULL);
            if(!bs_snapshot(game_win,path)) { require_test(++attempts<270,"naval screenshot"); --test_step; break; }
            g_signal_emit_by_name(game_insert,"clicked");
            break;
        }
        case 28: {
            g_autofree char *main=game_text(buffer);
            require_test(!game_win && g_str_has_prefix(main,"--!strict\n-- BloodStudio gameplay v1 ") &&
                         !strstr(main,"local function damage(") && strstr(main,"local function broadside(") &&
                         g_str_has_suffix(main,"print(hull_after_volley(400,120,45,3))\n"),"replace module, preserve call");
            g_free(test_file);
            test_file=g_build_filename(test_dir,"naval.rbxlx",NULL);
            bs_path(41,test_file);
            break;
        }
        case 29:
            require_test(g_file_test(test_file,G_FILE_TEST_IS_REGULAR),"naval module saved");
            test_click(1);
            break;
        case 30:
            require_test(count_parts(NULL)==1,"empty workspace before naval reopen");
            bs_path(40,test_file);
            break;
        case 31:
            require_test(count_parts(NULL)==initial_count+added,"naval scene restored");
            test_click(94);
            break;
        case 32: {
            require_test(game_win && gtk_widget_is_sensitive(game_insert),"reopen naval module");
            g_autofree char *src=game_text(game_src);
            require_test(strstr(src,"pub fn cannon_hit(") && strstr(src,"pub fn broadside(") &&
                         strstr(src,"pub fn hull_after_volley("),"all Blood functions retained");
            gtk_window_close(game_win);
            break;
        }
        case 33:
            test_click(13);
            break;
        case 34:
            require_test(mode==1 && script_status && !strcmp(script_status,"175\n"),"Luau VM hull = 175");
            test_click(15);
            break;
        case 35:
            if (g_getenv("BLOODSTUDIO_RENDER_TEST")) {
                shot_test_path = g_build_filename(test_dir,"studio_orbit.mp4",NULL);
                test_click(56);
            }
            break;
        case 36:
            if (g_getenv("BLOODSTUDIO_RENDER_TEST")) {
                if(shot_active || shot_test_path) { require_test(++attempts<1100,"render timeout"); --test_step; break; }
                require_test(shot_test_ok,"real MP4 render");
            }
            require_test(mission_roles && mission_briefs && mission_briefs->len==6 &&
                         g_list_model_get_n_items(G_LIST_MODEL(mission_roles))==6,"six Blood briefs");
            test_click(85);
            break;
        case 37: {
            GListModel *windows=gtk_window_get_toplevels();
            gboolean found=FALSE;
            for(guint i=0;i<g_list_model_get_n_items(windows);++i) {
                g_autoptr(GtkWindow) dialog=g_list_model_get_item(windows,i);
                if(!g_object_get_data(G_OBJECT(dialog),"agents")) continue;
                g_autofree char *path=g_build_filename(test_dir,"agents.png",NULL);
                if(!bs_snapshot(dialog,path)) { require_test(++attempts<1120,"agents screenshot"); --test_step; return G_SOURCE_CONTINUE; }
                found=TRUE;
                gtk_window_close(dialog);
                break;
            }
            require_test(found,"Agents dialog opened");
            g_print("Fusion OK: %s\n",test_dir);
            g_clear_pointer(&test_file,g_free);
            g_clear_pointer(&test_dir,g_free);
            post(91,0,0,0);
            return G_SOURCE_REMOVE;
        }
    }
    return G_SOURCE_CONTINUE;
}

void bs_fusion_test(const uint8_t *folder, size_t len) {
    g_autofree char *base=copy_text(folder,len);
    test_dir=g_build_filename(base,"Fusion-XXXXXX",NULL);
    require_test(g_mkdtemp(test_dir)!=NULL,"test directory");
    test_file=g_build_filename(test_dir,"complete.rbxlx",NULL);
    g_timeout_add(210,fusion_step,NULL);
}
