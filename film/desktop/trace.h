// SPDX-License-Identifier: GPL-3.0-only
// This replaces only the --self-test driver in a temporary build.
// Render the actual editor after each action. GTK owns the whole image.
#include <stdlib.h>
static int frame;
static void check_frame(bool ok) { if (!ok) { g_printerr("Capture failed at %d\n", frame); exit(1); } }
static char *capture_dir;
static void click(int action) {
    check_frame(gtk_widget_is_sensitive(buttons[action]));
    g_signal_emit_by_name(buttons[action], "clicked");
}
static void select_part(const char *name) {
    for (GtkWidget *row=gtk_widget_get_first_child(rows); row; row=gtk_widget_get_next_sibling(row)) {
        if (g_strcmp0(gtk_widget_get_tooltip_text(row),name)==0) {
            g_signal_emit_by_name(row, "clicked");
            return;
        }
    }
    check_frame(false);
}
static float ease(int first, int last) {
    float t = (float)(frame-first)/(last-first);
    return t*t*(3-2*t);
}
static void drag(int button, int first, int last, float dx, float dy) {
    if (frame < first || frame > last) return;
    if (frame == first) post(35,button,500,280);
    float t=ease(first,last);
    post(frame==last ? 37 : 36,button,dx*t,dy*t);
}
static void zoom_steps(int first, int last, float steps) {
    if (frame>first && frame<=last)
        post(38,0,0,steps*(ease(first,last)-ease(first+1,last+1)));
}
static void action(void) {
    drag(3,7,56,143,-11);
    zoom_steps(56,73,-1.35f);
    drag(2,74,87,-26,7);
    if(frame==76) g_signal_emit_by_name(tabs[1],"clicked");
    if(frame==88) select_part("Pont 01");
    if(frame==101) click(28);
    if(frame==115) click(24);
    if(frame==131) click(10);
    if(frame==144) {
        const char *fields[]={"Balise","-4","1","-4.5","2","1","2"};
        for (int i=0;i<7;i++)
            gtk_editable_set_text(GTK_EDITABLE(entries[i]), fields[i]);
    }
    if(frame==156) click(18);
    if(frame==163) click(26);
    if(frame==175) select_part("Pont 02");
    if(frame==185) g_signal_emit_by_name(tabs[4],"clicked");
    if(frame==188) click(17);
    if(frame==237) g_signal_emit_by_name(tabs[0],"clicked");
    if(frame==238) click(13);
    if(frame==239) {
        check_frame(mode==1 && timer && script_status && strstr(script_status,"Sky Islands"));
        // Drive the existing simulator with a fixed dt in place of its wall clock.
        g_source_remove(timer);
        timer=0;
    }
    drag(3,248,282,60.114f,25);
    if(frame>=239 && frame<403) {
        int input=0;
        if ((frame>=286 && frame<315) || (frame>=335 && frame<366))
            input=key_bit(GDK_KEY_w);
        if (frame==289 || frame==335) input |= key_bit(GDK_KEY_space);
        post(39,input,1.0f/48.0f,0);
    }
    drag(3,370,400,-145,-16);
    if(frame==403) click(15);
    if(frame==428) click(29);
    if(frame==501) click(87);
    if(frame==563) gtk_menu_button_popdown(GTK_MENU_BUTTON(profile_button));
    if(frame==492) {
        GListModel *windows=gtk_window_get_toplevels();
        gboolean dismissed=FALSE;
        for(guint i=0;i<g_list_model_get_n_items(windows);i++) {
            g_autoptr(GtkWindow) dialog=g_list_model_get_item(windows,i);
            if(gtk_window_get_transient_for(dialog)==win) {
                gtk_window_close(dialog);
                dismissed=TRUE;
                break;
            }
        }
        check_frame(dismissed);
    }
}
static gboolean record_frame(gpointer data) {
    (void)data;
    static int startup;
    if (++startup < 9) return G_SOURCE_CONTINUE;
    if(!gtk_widget_get_mapped(GTK_WIDGET(win))) return G_SOURCE_CONTINUE;
    g_autofree char *path = g_strdup_printf("%s/%04d.png",capture_dir,frame);
    if(frame>=429 && frame<492) {
        GListModel *windows=gtk_window_get_toplevels();
        gboolean captured=FALSE;
        for(guint i=0;i<g_list_model_get_n_items(windows);i++) {
            g_autoptr(GtkWindow) dialog=g_list_model_get_item(windows,i);
            if(gtk_window_get_transient_for(dialog)==win) captured=bs_snapshot(dialog,path);
        }
        if(!captured) return G_SOURCE_CONTINUE;
    } else if(frame>=502 && frame<563) {
        if(!bs_account_visible() || !bs_snapshot_menu(profile_button,path)) return G_SOURCE_CONTINUE;
    } else if (!bs_snapshot(win,path)) return G_SOURCE_CONTINUE;
    if(++frame==576) {
        check_frame(mode==0);
        g_free(capture_dir);
        post(91,0,0,0);
        return G_SOURCE_REMOVE;
    }
    action();
    return G_SOURCE_CONTINUE;
}
void bs_exercise(const uint8_t *folder,size_t len) {
    capture_dir = copy_text(folder,len);
    g_timeout_add(38,record_frame,NULL);
}

// The production capture hook is not used by the film harness.
void bs_capture_only(void) {}
