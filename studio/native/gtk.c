// SPDX-License-Identifier: GPL-3.0-only
// GTK 4 adapter. All scene state, commands, camera and simulation live in Blood.
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#define _GNU_SOURCE // memfd_create
#include <gtk/gtk.h>
#include "account.h"
#include "camera_input.h"
#include "project_ui.h"
#include <gtksourceview/gtksource.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

extern void bs_paint(GtkDrawingArea*, cairo_t*, int, int, gpointer);
extern bool bs_snapshot(GtkWindow*, const char*);
extern bool bs_snapshot_menu(GtkWidget*, const char*);
extern void bs_choose(GtkWindow*, int32_t, const char*);

enum { COMMANDS = 99 };
typedef struct { int32_t kind, value; float x, y; char *path; float px, py; } Input;
// An immutable binary document reuses the main drawing area. Its own
// controllers are attached only while it is the active document.
static GtkWidget *binary_dock, *binary_bar, *document_box, *dock_pages, *test_bar;
static GtkEventController *scene_drag, *scene_wheel;
static gboolean prior_tabs;
void bs_unmount_binary(void);
extern bool bs_binary_pending(void);
extern bool bs_binary_focus_key(GtkWidget *dock);
extern bool bs_binary_camera_key(GtkWidget *dock,guint key);
static GQueue queue;
static Input current;
static GtkWindow *win;
static GtkWidget *canvas, *stack, *rows, *props, *entries[8], *bars[6], *buttons[COMMANDS];
static GtkWidget *status, *title, *message, *hints, *script, *find, *output, *origin;
static GtkTextBuffer *buffer;
static char *script_status, *updates;
static int keys, mode, tool, page;
static gboolean replacing;
static gint64 last_tick;
static guint timer;
static void post(int32_t kind, int32_t value, float x, float y) {
    Input *ev = g_new0(Input,1);
    *ev = (Input){kind,value,x,y,NULL,0,0};
    g_queue_push_tail(&queue,ev);
}
void bs_path(int32_t event, const char *path) {
    if (!path) return;
    post(event,0,0,0);
    ((Input*)g_queue_peek_tail(&queue))->path = g_strdup(path);
}
static GtkWidget *style(GtkWidget *w, const char *name) {
    gtk_widget_add_css_class(w,name);
    return w;
}
static void append(GtkWidget *parent, GtkWidget *child) { gtk_box_append(GTK_BOX(parent),child); }
static GtkWidget *box(bool vertical, int spacing) {
    return gtk_box_new(vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL, spacing);
}
static GtkWidget *wide(GtkWidget *w) { gtk_widget_set_hexpand(w,TRUE); return w; }
static GtkWidget *label(const char *text, const char *css) {
    GtkWidget *w = style(gtk_label_new(text), css);
    gtk_label_set_xalign(GTK_LABEL(w),0);
    return w;
}
static GtkWidget *short_label(const char *css) {
    GtkWidget *w = wide(label("",css));
    gtk_label_set_ellipsize(GTK_LABEL(w), PANGO_ELLIPSIZE_END);
    gtk_label_set_single_line_mode(GTK_LABEL(w),TRUE);
    return w;
}
static GtkWidget *scroll(GtkWidget *child, bool horizontal) {
    GtkWidget *w = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(w),horizontal ? GTK_POLICY_AUTOMATIC : GTK_POLICY_NEVER,
                                   horizontal ? GTK_POLICY_NEVER : GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(w),child);
    if (!horizontal) gtk_widget_set_vexpand(w,TRUE);
    return w;
}
static void activate(GtkWidget *w, gpointer data) {
    (void)w;
    int id = GPOINTER_TO_INT(data);
    if (id >= 1000) post(32,id-1000,0,0);
    else post(id,0,0,0);
}
static gboolean closing(GtkWindow *w, gpointer data) {
    (void)w; (void)data;
    if (binary_dock) bs_close_binary();
    else post(90,0,0,0);
    return TRUE;
}
static void confirmed(GObject *dialog, GAsyncResult *res, gpointer data) {
    if (gtk_alert_dialog_choose_finish(GTK_ALERT_DIALOG(dialog),res,NULL)==1)
        post(GPOINTER_TO_INT(data),0,0,0);
    else if (GPOINTER_TO_INT(data)==52) post(53,0,0,0);
}
void bs_confirm(int32_t id) {
    GtkAlertDialog *d = gtk_alert_dialog_new("Abandonner les modifications ?");
    const char *options[] = {"Annuler","Abandonner",NULL};
    gtk_alert_dialog_set_buttons(d,options);
    gtk_alert_dialog_set_cancel_button(d,0);
    gtk_alert_dialog_set_default_button(d,0);
    gtk_alert_dialog_set_detail(d,"Pour les conserver, annulez et enregistrez une copie.");
    gtk_alert_dialog_choose(d,win,NULL,confirmed,GINT_TO_POINTER(id));
    g_object_unref(d);
}
static void changed(GtkTextBuffer *b, gpointer data) {
    (void)b; (void)data;
    if (!replacing) post(33,0,0,0);
}
static void resize(GtkDrawingArea *area,int w,int h,gpointer data) {
    (void)area; (void)data; if (w>0 && h>0) post(34,0,w,h);
}
static void drag_begin(GtkGestureDrag *g,double x,double y,gpointer data) {
    (void)data; gtk_widget_grab_focus(canvas);
    int button = gtk_gesture_single_get_current_button(GTK_GESTURE_SINGLE(g));
    if (gtk_event_controller_get_current_event_state(GTK_EVENT_CONTROLLER(g))&GDK_SHIFT_MASK)
        button+=10;
    post(35,button,x,y);
}
static void drag_change(GtkGestureDrag *g,double x,double y,gpointer data) {
    (void)g;
    Input *tail = g_queue_peek_tail(&queue);
    int kind = GPOINTER_TO_INT(data);
    if (tail && kind==36 && tail->kind==36) { tail->x=x; tail->y=y; }
    else post(kind,0,x,y);
}
static gboolean zoom(GtkEventControllerScroll *c,double dx,double dy,gpointer data) {
    (void)data; (void)dx;
    BsWheel w=bs_wheel_input(c,dy,gtk_widget_get_width(canvas),gtk_widget_get_height(canvas),0,0,1);
    if (w.notches) {
        post(38,w.fine,0,(float)w.notches);
        Input *ev=g_queue_peek_tail(&queue);
        ev->px=(float)w.x;
        ev->py=(float)w.y;
    }
    return TRUE;
}

void bs_wheel_pointer(float *x,float *y) {
    *x=current.px;
    *y=current.py;
}
// A Roblox project is a binary view that accepts a few commands.
static bool project_view, code_shown, remounting;
static GtkWidget *code_page;
static GtkTextBuffer *code_text;
// A whole game is being played, see live.h.
static bool live_on;
static bool live_pressed(guint key,GdkModifierType state);
static void live_key(guint key,bool down);
void bs_live_stop(void);
static bool docked_command(int id) {
    if (project_view && (id==13 || id==14 || id==15)) return true;
    return id==80 || id==81 || (project_view && (id==2 || id==74 || id==61 || id==65 || id==66 || id==75 || id==76 || id==90 || id==97 || id==98));
}
static bool project_key(guint key,GdkModifierType state);
static bool duo_mode;
void bs_duo(bool enabled) { duo_mode=enabled; keys=0; }
static int key_bit(guint key) {
    if (duo_mode) switch (key) {
        case GDK_KEY_Up: return 32;
        case GDK_KEY_Down: return 64;
        case GDK_KEY_Left: return 128;
        case GDK_KEY_Right: return 256;
        case GDK_KEY_Return: case GDK_KEY_KP_Enter: return 512;
    }
    switch (gdk_keyval_to_lower(key)) {
        case GDK_KEY_w: case GDK_KEY_z: case GDK_KEY_Up: return 1;
        case GDK_KEY_s: case GDK_KEY_Down: return 2;
        case GDK_KEY_a: case GDK_KEY_q: case GDK_KEY_Left: return 4;
        case GDK_KEY_d: case GDK_KEY_Right: return 8;
        case GDK_KEY_space: return 16;
        default: return 0;
    }
}
static void request(int id);
static void expand(bool server,bool on);
static gboolean pressed(GtkEventControllerKey *c,guint key,guint code,GdkModifierType state,gpointer data) {
    (void)c; (void)code; (void)data;
    if (live_on && !bs_account_visible()) return live_pressed(key,state);
    if (binary_dock) {
        if (project_view && project_key(key,state)) return TRUE;
        if (project_view && key==GDK_KEY_F5 && !(state&GDK_SHIFT_MASK)) { post(13,0,0,0); return TRUE; }
        if (key==GDK_KEY_Escape || ((state&GDK_CONTROL_MASK) && gdk_keyval_to_lower(key)==GDK_KEY_w)) {
            bs_close_binary();
            return TRUE;
        }
        if (!(state & (GDK_CONTROL_MASK|GDK_ALT_MASK|GDK_SUPER_MASK)) &&
            gdk_keyval_to_lower(key)==GDK_KEY_f)
            return bs_binary_focus_key(binary_dock);
        if ((state&GDK_CONTROL_MASK) && !(state&(GDK_ALT_MASK|GDK_SUPER_MASK)))
            return bs_binary_camera_key(binary_dock,key);
        // Let Explorer and the read-only text widgets receive keyboard input.
        return FALSE;
    }
    if (bs_account_visible()) return FALSE;
    bool ctrl = state&GDK_CONTROL_MASK;
    bool in_view = gtk_window_get_focus(win)==canvas;
    key = gdk_keyval_to_lower(key);
    int command=0;
    if (key==GDK_KEY_F5) command=(state&GDK_SHIFT_MASK)?15:13;
    else if (key==GDK_KEY_F7 && !mode) command=95;
    else if (key==GDK_KEY_F11) command=65;
    else if ((state&GDK_ALT_MASK) && key==GDK_KEY_p) command=29;
    else if ((state&GDK_ALT_MASK) && key==GDK_KEY_x) command=62;
    else if ((state&GDK_ALT_MASK) && key==GDK_KEY_g) command=19;
    else if (ctrl && (state&GDK_SHIFT_MASK) && key==GDK_KEY_p) command=83;
    else if (ctrl && key==GDK_KEY_f) command=page?70:84;
    else if (ctrl && key==GDK_KEY_g && page) command=71;
    else if (page && key==GDK_KEY_Escape) command=77;
    else if (in_view && ctrl && (key==GDK_KEY_equal || key==GDK_KEY_plus)) command=43;
    else if (in_view && ctrl && key==GDK_KEY_minus) command=44;
    else if (in_view && ctrl && key==GDK_KEY_0) command=20;
    else if (in_view && ctrl && key==GDK_KEY_r) command=28;
    else if (key==GDK_KEY_Escape && (mode || in_view)) { post(15,0,0,0); return TRUE; }
    else if (ctrl && key==GDK_KEY_4) command=31;
    else if (page && ctrl && key==GDK_KEY_bracketright) command=78;
    else if (page && ctrl && key==GDK_KEY_bracketleft) command=79;
    else if (ctrl && key==GDK_KEY_m && !mode) command=88;
    else if (ctrl && key==GDK_KEY_s) command=3;
    else if (ctrl && key==GDK_KEY_o) command=2;
    else if (ctrl && key==GDK_KEY_n) command=1;
    else if (in_view && ctrl && key==GDK_KEY_z) command=(state&GDK_SHIFT_MASK)?5:4;
    else if (in_view && ctrl && key==GDK_KEY_y) command=5;
    else if (in_view && ctrl && key==GDK_KEY_d) command=10;
    else if (in_view && ctrl && key==GDK_KEY_x) command=45;
    else if (in_view && ctrl && key==GDK_KEY_c) command=46;
    else if (in_view && ctrl && key==GDK_KEY_v && !(state&GDK_SHIFT_MASK)) command=47;
    else if (in_view && mode && key_bit(key)) { keys |= key_bit(key); return TRUE; }
    else if (in_view && key==GDK_KEY_Delete) command=11;
    else if (in_view && key==GDK_KEY_f) command=12;
    else if (in_view && key>=GDK_KEY_1 && key<=GDK_KEY_3) command=6+key-GDK_KEY_1;
    if (!command) return FALSE;
    if (!buttons[command] || gtk_widget_is_sensitive(buttons[command])) request(command);
    return TRUE;
}
static void released(GtkEventControllerKey *c,guint key,guint code,GdkModifierType state,gpointer data) {
    (void)c; (void)code; (void)state; (void)data; keys &= ~key_bit(key);
    if (live_on) live_key(key,false);
}
static void blur(GtkEventControllerFocus *c,gpointer data) { (void)c; (void)data; keys=0; }
static gboolean tick(gpointer data) {
    (void)data;
    gint64 now = g_get_monotonic_time();
    float dt = (now-last_tick)/1000000.0;
    // A slow picture must not leave a queue of late ticks.
    Input *tail = g_queue_peek_tail(&queue);
    if (tail && tail->kind==39) { tail->x+=dt; tail->value=keys; }
    else post(39,keys,dt,0);
    last_tick=now;
    return G_SOURCE_CONTINUE;
}
static void cancelled(GtkGesture *gesture,GdkEventSequence *seq,gpointer data) {
    (void)gesture; (void)seq; (void)data;
    post(37,-1,0,0);
}
static void listen(void) {
    g_signal_connect(win,"close-request",G_CALLBACK(closing),NULL);
    g_signal_connect(canvas,"resize",G_CALLBACK(resize),NULL);
    GtkGesture *drag=gtk_gesture_drag_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(drag),0);
    g_signal_connect(drag,"cancel",G_CALLBACK(cancelled),NULL);
    g_signal_connect(drag,"drag-begin",G_CALLBACK(drag_begin),NULL);
    g_signal_connect(drag,"drag-update",G_CALLBACK(drag_change),GINT_TO_POINTER(36));
    g_signal_connect(drag,"drag-end",G_CALLBACK(drag_change),GINT_TO_POINTER(37));
    scene_drag=GTK_EVENT_CONTROLLER(drag);
    gtk_widget_add_controller(canvas,scene_drag);
    GtkEventController *wheel=gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
    g_signal_connect(wheel,"scroll",G_CALLBACK(zoom),NULL);
    scene_wheel=wheel;
    gtk_widget_add_controller(canvas,wheel);
    GtkEventController *keyboard=gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(keyboard,GTK_PHASE_CAPTURE);
    g_signal_connect(keyboard,"key-pressed",G_CALLBACK(pressed),NULL);
    g_signal_connect(keyboard,"key-released",G_CALLBACK(released),NULL);
    gtk_widget_add_controller(GTK_WIDGET(win),keyboard);
    GtkEventController *focus=gtk_event_controller_focus_new();
    g_signal_connect(focus,"leave",G_CALLBACK(blur),NULL);
    gtk_widget_add_controller(canvas,focus);
}
static void filter(GtkEditable *search,gpointer data);

#include "theme.h"

static void invalid_css(GtkCssProvider *p,GtkCssSection *section,GError *error,gpointer data) {
    (void)p; (void)section; (void)data; g_printerr("%s\n",error->message);
}
static GtkWidget *source_page(GtkWidget **view,GtkTextBuffer **text) {
    GtkSourceBuffer *b=gtk_source_buffer_new(NULL);
    GtkSourceLanguage *lua=gtk_source_language_manager_get_language(gtk_source_language_manager_get_default(),"lua");
    if (lua) gtk_source_buffer_set_language(b,lua);
    GtkSourceStyleScheme *scheme=gtk_source_style_scheme_manager_get_scheme(gtk_source_style_scheme_manager_get_default(),"Adwaita-dark");
    if (scheme) gtk_source_buffer_set_style_scheme(b,scheme);
    *text=GTK_TEXT_BUFFER(b);
    GtkWidget *w=*view=gtk_source_view_new_with_buffer(b);
    g_object_unref(b);
    gtk_source_view_set_show_line_numbers(GTK_SOURCE_VIEW(w),TRUE);
    gtk_source_view_set_auto_indent(GTK_SOURCE_VIEW(w),TRUE);
    gtk_source_view_set_tab_width(GTK_SOURCE_VIEW(w),4);
    gtk_source_view_set_highlight_current_line(GTK_SOURCE_VIEW(w),TRUE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(w),TRUE);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(w),12);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(w),12);
    GtkWidget *scroller=gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller),w);
    return scroller;
}
static GtkWidget *editor(void) {
    GtkWidget *scroller=source_page(&script,&buffer);
    g_signal_connect(buffer,"changed",G_CALLBACK(changed),NULL);
    return scroller;
}

static char *copy_text(const uint8_t *text,size_t n) {
    return n ? g_strndup((const char*)text,n) : g_strdup("");
}

static void open_sculta(void);
#include "wardrobe.h"
#include "chrome.h"
#include "missions.h"
#include <glib/gstdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
extern bool bs_save_copy(const uint8_t *, size_t, const uint8_t *, size_t);

// Local source only. The bounded read also covers a file growing after stat.
static char *local_source(const char *path, const char *suffix, const gsize limit) {
    if (!path || !g_str_has_suffix(path, suffix) ||
        g_file_test(path, G_FILE_TEST_IS_SYMLINK) || !g_file_test(path, G_FILE_TEST_IS_REGULAR)) return NULL;
    int flags = O_RDONLY | O_NONBLOCK;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
    int fd = g_open(path, flags, 0);
    if (fd < 0) return NULL;
    struct stat st;
    gsize used = 0;
    g_autofree char *text = g_malloc(limit + 1);
    gboolean ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size >= 0 && (guint64)st.st_size <= limit;
    while (ok && used < limit + 1) {
        ssize_t got = read(fd, text + used, limit + 1 - used);
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) { ok = FALSE; break; }
        if (!got) break;
        used += (gsize)got;
    }
    close(fd);
    if (!ok || used > limit || !g_utf8_validate(text, used, NULL)) return NULL;
    text[used] = 0;
    return g_steal_pointer(&text);
}

#include "gameplay.h"
#include "project.h"
#include "live.h"

bool bs_init(void) {
    g_set_application_name("BloodStudio");
    if (!gtk_init_check()) return false;
    GtkCssProvider *css=gtk_css_provider_new();
    g_signal_connect(css,"parsing-error",G_CALLBACK(invalid_css),NULL);
#if GTK_CHECK_VERSION(4,12,0)
    gtk_css_provider_load_from_string(css,theme);
#else
    gtk_css_provider_load_from_data(css,theme,-1);
#endif
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    win=GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(win,"BloodStudio");
    desktop();
    listen();
    return true;
}
void bs_show(void) {
    append(bars[2],icon_button(82,"x",14,"Close script tab"));
    dock_state();
    gtk_window_present(win);
    if (!binary_dock) gtk_widget_grab_focus(canvas);
}
static void choose_character(GObject *dialog,GAsyncResult *res,gpointer data) {
    (void)data;
    int choice=gtk_alert_dialog_choose_finish(GTK_ALERT_DIALOG(dialog),res,NULL);
    if (!binary_dock && !mode && (choice==1 || choice==2)) post(choice==1 ? 57 : 59,0,0,0);
}

void bs_character(void) {
    if (binary_dock || mode) return;
    g_autoptr(GtkAlertDialog) d=gtk_alert_dialog_new("Ajouter un personnage Roblox");
    const char *choices[]={"Annuler","Départ du joueur","PNJ R15",NULL};
    gtk_alert_dialog_set_buttons(d,choices);
    gtk_alert_dialog_set_cancel_button(d,0);
    gtk_alert_dialog_set_default_button(d,0);
    gtk_alert_dialog_set_modal(d,TRUE);
    gtk_alert_dialog_set_detail(d,"Le départ ajoute un SpawnLocation pour votre avatar. "
        "Le PNJ insère un script dans Main uniquement si le script est vide. "
        "Roblox Studio crée le personnage au lancement. BloodStudio affiche un aperçu local.");
    gtk_alert_dialog_choose(d,win,NULL,choose_character,NULL);
}

void bs_insert_npc(const uint8_t *source,size_t len) {
    if (binary_dock || mode || gtk_text_buffer_get_char_count(buffer) || len>G_MAXINT) return;
    gtk_text_buffer_begin_user_action(buffer);
    gtk_text_buffer_insert_at_cursor(buffer,(const char*)source,(int)len);
    gtk_text_buffer_end_user_action(buffer);
}

void bs_row(int32_t id,bool selected,const uint8_t *text,size_t n,const uint8_t *kind,size_t k) {
    if (!id) {
        GtkWidget *child;
        while ((child=gtk_widget_get_first_child(rows))) gtk_box_remove(GTK_BOX(rows),child);
        return;
    }
    g_autofree char *name=copy_text(text,n);
    GtkWidget *button=style(gtk_button_new(),"tree");
    style(button,"nested");
    if(selected) style(button,"selected");
    GtkWidget *child=box(false,7);
    g_autofree char *type=copy_text(kind,k);
    bool spawn=!strcmp(type,"SpawnLocation"), seat=!strcmp(type,"Seat");
    append(child,style(glyph(spawn?"flag":seat?"armchair":"cube",15),
                       spawn?"teal":seat?"orange":"violet"));
    g_object_set_data_full(G_OBJECT(button),"part-class",g_steal_pointer(&type),g_free);
    GtkWidget *part=short_label("part");
    gtk_label_set_text(GTK_LABEL(part),name);
    append(child,part);
    gtk_widget_set_tooltip_text(button,name);
    gtk_button_set_child(GTK_BUTTON(button),child);
    g_signal_connect(button,"clicked",G_CALLBACK(activate),GINT_TO_POINTER(1000+id));
    append(rows,button);
}
void bs_set(int32_t field,const uint8_t *text,size_t n) {
    if (field>=20) { live_set(field,text,n); return; }
    g_autofree char *s=copy_text(text,n);
    if (field==8) { write_log(s); return; }
    if (field==9) gtk_window_set_title(win,s);
    if (field<7) gtk_editable_set_text(GTK_EDITABLE(entries[field]),s);
    else if (field==7) {
        replacing=TRUE;
        gtk_text_buffer_set_text(buffer,s,-1);
        replacing=FALSE;
    } else {
        GtkWidget *w=field==9?title:field==10?hints:origin;
        gtk_label_set_text(GTK_LABEL(w),s);
        gtk_widget_set_tooltip_text(w,s);
    }
}
uint64_t bs_get(int32_t field,uint8_t *out,size_t cap) {
    g_autofree char *source=NULL;
    const char *text;
    if (field<7) text=gtk_editable_get_text(GTK_EDITABLE(entries[field]));
    else if (field==7) {
        GtkTextIter start,end;
        gtk_text_buffer_get_bounds(buffer,&start,&end);
        text=source=gtk_text_buffer_get_text(buffer,&start,&end,TRUE);
    } else if (field==9) text=script_status;
    else if (field==10) text=updates;
    else if (field==12) {
        if (!game_win) return 0;
        if (gtk_text_buffer_get_char_count(game_src)>8192) return 0;
        text=source=game_text(game_src);
    } else if (field==13) {
        if (!code_shown) return 0;
        GtkTextIter start,end;
        gtk_text_buffer_get_bounds(code_text,&start,&end);
        text=source=gtk_text_buffer_get_text(code_text,&start,&end,TRUE);
    } else if (field>=20) text=source=live_get(field);
    else text=current.path;
    size_t n=text ? strlen(text) : 0;
    if(n && n<=cap) memcpy(out,text,n);
    return n;
}
void bs_refresh(int32_t next,int32_t selected_tool,bool selected,bool code,bool grid,bool snap,bool pasted) {
    if(mode!=next) {
        if(timer) { g_source_remove(timer); timer=0; }
        keys=0; last_tick=g_get_monotonic_time();
        if(next==1) timer=g_timeout_add(16,tick,NULL);
    }
    mode=next; tool=selected_tool; page=code;
    for(int i=1;i<COMMANDS;i++) {
        if(!buttons[i]) continue;
        bool enable=mode==0 || i>=60;
        if(i==19) enable=true;
        if(i==95) enable=!mode;
        if(i==96) enable=!page;
        if(i==10 || i==11 || i==18 || i==28 || i==69) enable=selected && !mode;
        if(i==10 || i==11 || i==28) enable=selected && !mode && !page;
        if(i==45 || i==46) enable=selected && !mode && !page;
        if(i==47 || i==48) enable=pasted && !mode && !page;
        if(i==13) enable=mode!=1;
        if(i==14) enable=mode==1;
        if(i==15) enable=mode!=0;
        if(i==70 || i==71 || i==68 || i==72 || i==73 || i==85 || i==88 || i==92 || i==94) enable=!mode;
        if(i==78 || i==79) enable=page && !mode;
        if(i==97) enable=!mode;
        if(i==98) enable=project_view && !mode;
        if(project_view && !docked_command(i)) enable=false;
        for(GSList *link=instances[i];link;link=link->next) {
            GtkWidget *w=link->data;
            gtk_widget_set_sensitive(w,enable);
            if(i<60) active(w,i==tool || (i==19 && grid) || (i==30 && snap) ||
                (gtk_widget_has_css_class(w,"tab") && i==(page ? 17 : 16)));
        }
    }
    if (binary_dock || live_on) return;
    if(page) visible(bars[2],true);
    visible(props,selected);
    static bool previously_selected;
    if(selected && !previously_selected) expand(false,true);
    previously_selected=selected;
    if(!page) visible(script_query,false);
    gtk_widget_set_sensitive(props,selected && !mode);
    gtk_widget_set_sensitive(rows,!mode);
    filter(GTK_EDITABLE(find),NULL);
    gtk_stack_set_visible_child_name(GTK_STACK(stack),page ? "source" : "scene");
}
void bs_focus(void) { if (!binary_dock && !live_on) gtk_widget_grab_focus(page ? (shown(script_query)?script_query:script) : canvas); }
void bs_redraw(void) { gtk_widget_queue_draw(canvas); }
void bs_dialog(int32_t kind) {
    bs_choose(win,kind,kind==41 ? "Place.rbxlx" : kind==93 ? "studio_orbit.blood" : NULL);
}
int32_t bs_next(int32_t *value,float *x,float *y) {
    Input *ev;
    for (;;) {
        // A camera command lives on the mounted dock, never on a queued
        // pointer to a view that may have closed during event processing.
        if (binary_dock && bs_binary_pending()) {
            *value=0; *x=*y=0;
            return 100;
        }
        if (g_queue_is_empty(&queue)) {
            g_main_context_iteration(NULL,TRUE);
            continue;
        }
        ev=g_queue_pop_head(&queue);
        // Never dispatch edits, Play, save or upload to the hidden scene.
        // Allow layout, dirty tracking and the test harness exit. 122 is the
        // answer of a studio command, 121 to 129 belong to an open project.
        if (!binary_dock || ev->kind==156 || ev->kind==34 || ev->kind==33 || ev->kind==91 || ev->kind==122) break;
        // 150 to 159 and the clock belong to a game being played.
        if (live_on && (ev->kind==39 || ev->kind==90 || ev->kind==105 || (ev->kind>=150 && ev->kind<160))) break;
        if (project_view && (docked_command(ev->kind) || ev->kind==40 || ev->kind==155 || (ev->kind>120 && ev->kind<130))) break;
        g_free(ev->path);
        g_free(ev);
    }
    g_free(current.path); current=*ev; g_free(ev);
    *value=current.value; *x=current.x; *y=current.y;
    return current.kind;
}
static void photo_shutdown(void);
static void shot_shutdown(void);
void bs_follow_game(bool on);
void bs_quit(void) {
    bs_live_stop();
    if (binary_dock) bs_unmount_binary();
    fitting_close();
    photo_shutdown();
    shot_shutdown();
    bs_account_close();
    if (timer) g_source_remove(timer);
    bs_follow_game(false);
    project_shutdown();
    g_free(script_status); g_free(updates);
    for(int i=0;i<COMMANDS;i++) g_slist_free(instances[i]);
    gtk_window_destroy(win);
    g_clear_object(&mission_roles);
    g_clear_pointer(&mission_briefs,g_ptr_array_unref);
    g_free(current.path);
    while(!g_queue_is_empty(&queue)) {
        Input *ev=g_queue_pop_head(&queue);
        g_free(ev->path); g_free(ev);
    }
}

#include "sculta.c"
#include "render_shot.h"
#include "photo.h"

void bs_photo(bool recapture) {
    if (!recapture) photo_open();
    else if (photo.window) photo_capture(NULL,NULL);
}
#include "exercise.h"
#include "fusion_test.h"
#include "game.h"
#include "project_test.h"

// An optional, separately built Luau process lives next to the executable.
// No shell, user-supplied paths, environment or inherited editor descriptors.

int32_t bs_execute(const uint8_t *source, size_t n) {
    g_clear_pointer(&script_status,g_free);
    g_clear_pointer(&updates,g_free);
    g_autofree char *exe=g_file_read_link("/proc/self/exe",NULL);
    if (!exe) return -1;
    g_autofree char *dir=g_path_get_dirname(exe);
    g_autofree char *helper=g_build_filename(dir,"bloodstudio-luau",NULL);
    g_autoptr(GSubprocessLauncher) launcher=g_subprocess_launcher_new(
        G_SUBPROCESS_FLAGS_STDIN_PIPE|G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE);
    char *env[]={"LANG=C",NULL};
    g_subprocess_launcher_set_environ(launcher,env);
    g_subprocess_launcher_set_cwd(launcher,"/");
    g_autoptr(GSubprocess) child=g_subprocess_launcher_spawn(launcher,NULL,helper,NULL);
    if (!child) return -1;
    g_autofree char *text=copy_text(source,n);
    if(!g_subprocess_communicate_utf8(child,text,NULL,&updates,&script_status,NULL)) {
        g_subprocess_force_exit(child);
        return 2;
    }
    return g_subprocess_get_successful(child) ? 0 : 1;
}
