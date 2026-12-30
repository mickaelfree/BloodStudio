// SPDX-License-Identifier: GPL-3.0-only
// GTK 4 adapter. All scene state, commands, camera and simulation live in Blood.
#include <gtk/gtk.h>
#include <gtksourceview/gtksource.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

extern void bs_paint(GtkDrawingArea*, cairo_t*, int, int, gpointer);
extern bool bs_snapshot(GtkWindow*, const char*);
extern void bs_choose(GtkWindow*, int32_t, const char*);

typedef struct { int32_t kind, value; float x, y; char *path; } Input;
static GQueue queue;
static Input current;
static GtkWindow *win;
static GtkWidget *canvas, *stack, *rows, *props, *entries[8], *bars[6], *buttons[96];
static GtkWidget *status, *title, *message, *hints, *script, *find, *output, *origin;
static GtkTextBuffer *buffer;
static char *script_status, *updates;
static int keys, mode, tool, page;
static gboolean replacing;
static gint64 last_tick;
static guint timer;
static void post(int32_t kind, int32_t value, float x, float y) {
    Input *ev = g_new0(Input,1);
    *ev = (Input){kind,value,x,y,NULL};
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
    (void)w; (void)data; post(90,0,0,0); return TRUE;
}
static void confirmed(GObject *dialog, GAsyncResult *res, gpointer data) {
    if (gtk_alert_dialog_choose_finish(GTK_ALERT_DIALOG(dialog),res,NULL)==1)
        post(GPOINTER_TO_INT(data),0,0,0);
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
    (void)c; (void)data; post(38,0,dx,dy); return TRUE;
}
static int key_bit(guint key) {
    switch (gdk_keyval_to_lower(key)) {
        case GDK_KEY_w: case GDK_KEY_z: case GDK_KEY_Up: return 1;
        case GDK_KEY_s: case GDK_KEY_Down: return 2;
        case GDK_KEY_a: case GDK_KEY_q: case GDK_KEY_Left: return 4;
        case GDK_KEY_d: case GDK_KEY_Right: return 8;
        case GDK_KEY_space: return 16;
        default: return 0;
    }
}
static gboolean pressed(GtkEventControllerKey *c,guint key,guint code,GdkModifierType state,gpointer data) {
    (void)c; (void)code; (void)data;
    bool ctrl = state&GDK_CONTROL_MASK;
    bool in_view = gtk_widget_has_focus(canvas);
    key = gdk_keyval_to_lower(key);
    int command=0;
    if (key==GDK_KEY_F5) command=13;
    else if (in_view && ctrl && key==GDK_KEY_r) command=28;
    else if (key==GDK_KEY_Escape && mode) command=15;
    else if (ctrl && key==GDK_KEY_s) command=3;
    else if (ctrl && key==GDK_KEY_o) command=2;
    else if (ctrl && key==GDK_KEY_n) command=1;
    else if (in_view && ctrl && key==GDK_KEY_z) command=(state&GDK_SHIFT_MASK)?5:4;
    else if (in_view && ctrl && key==GDK_KEY_y) command=5;
    else if (in_view && ctrl && key==GDK_KEY_d) command=10;
    else if (in_view && mode && key_bit(key)) { keys |= key_bit(key); return TRUE; }
    else if (in_view && key==GDK_KEY_Delete) command=11;
    else if (in_view && key==GDK_KEY_f) command=12;
    else if (in_view && key>=GDK_KEY_1 && key<=GDK_KEY_3) command=6+key-GDK_KEY_1;
    if (!command) return FALSE;
    post(command,0,0,0); return TRUE;
}
static void released(GtkEventControllerKey *c,guint key,guint code,GdkModifierType state,gpointer data) {
    (void)c; (void)code; (void)state; (void)data; keys &= ~key_bit(key);
}
static void blur(GtkEventControllerFocus *c,gpointer data) { (void)c; (void)data; keys=0; }
static gboolean tick(gpointer data) {
    (void)data;
    gint64 now = g_get_monotonic_time();
    post(39,keys,(now-last_tick)/1000000.0,0);
    last_tick=now;
    return G_SOURCE_CONTINUE;
}
static void cancelled(GtkGesture *gesture,GdkEventSequence *seq,gpointer data) {
    (void)gesture; (void)seq; (void)data;
    post(37,0,0,0);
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
    gtk_widget_add_controller(canvas,GTK_EVENT_CONTROLLER(drag));
    GtkEventController *wheel=gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
    g_signal_connect(wheel,"scroll",G_CALLBACK(zoom),NULL);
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
static void filter(GtkSearchEntry *search,gpointer data) {
    (void)data;
    const char *pattern=gtk_editable_get_text(GTK_EDITABLE(search));
    for(GtkWidget *row=gtk_widget_get_first_child(rows);row;row=gtk_widget_get_next_sibling(row)) {
        const char *name=gtk_widget_get_tooltip_text(row);
        gtk_widget_set_visible(row,!pattern[0] || g_str_match_string(pattern,name,TRUE));
    }
}

#include "theme.h"

static void invalid_css(GtkCssProvider *p,GtkCssSection *section,GError *error,gpointer data) {
    (void)p; (void)section; (void)data; g_printerr("%s\n",error->message);
}
static GtkWidget *editor(void) {
    GtkSourceBuffer *b=gtk_source_buffer_new(NULL);
    GtkSourceLanguage *lua=gtk_source_language_manager_get_language(gtk_source_language_manager_get_default(),"lua");
    if (lua) gtk_source_buffer_set_language(b,lua);
    GtkSourceStyleScheme *scheme=gtk_source_style_scheme_manager_get_scheme(gtk_source_style_scheme_manager_get_default(),"Adwaita-dark");
    if (scheme) gtk_source_buffer_set_style_scheme(b,scheme);
    buffer=GTK_TEXT_BUFFER(b);
    script=gtk_source_view_new_with_buffer(b);
    g_object_unref(b);
    gtk_source_view_set_show_line_numbers(GTK_SOURCE_VIEW(script),TRUE);
    gtk_source_view_set_auto_indent(GTK_SOURCE_VIEW(script),TRUE);
    gtk_source_view_set_tab_width(GTK_SOURCE_VIEW(script),4);
    gtk_source_view_set_highlight_current_line(GTK_SOURCE_VIEW(script),TRUE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(script),TRUE);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(script),12);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(script),12);
    g_signal_connect(buffer,"changed",G_CALLBACK(changed),NULL);
    GtkWidget *scroller=gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller),script);
    return scroller;
}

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
    gtk_window_set_default_size(win,1360,820);
    GtkWidget *root=style(box(true,0),"shell");
    gtk_window_set_child(win,root);
    bars[0]=style(box(false,4),"header");
    bars[1]=style(box(false,4),"ribbon");
    bars[2]=style(box(false,3),"tabs");
    append(root,bars[0]);
    append(bars[0],label("BloodStudio","brand"));
    title=short_label("title");
    append(bars[0],title);
    append(root,scroll(bars[1],true));

    GtkWidget *body=gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_vexpand(body,TRUE);
    append(root,body);
    GtkWidget *center=box(true,0);
    gtk_paned_set_start_child(GTK_PANED(body),center);
    gtk_paned_set_resize_end_child(GTK_PANED(body),FALSE);
    gtk_paned_set_shrink_end_child(GTK_PANED(body),FALSE);
    append(center,bars[2]);
    stack=wide(gtk_stack_new());
    gtk_widget_set_vexpand(stack,TRUE);
    append(center,stack);
    canvas=gtk_drawing_area_new();
    gtk_widget_set_focusable(canvas,TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(canvas),bs_paint,NULL,NULL);
    gtk_stack_add_named(GTK_STACK(stack),canvas,"scene");
    gtk_stack_add_named(GTK_STACK(stack),editor(),"source");
    output=style(box(true,3),"output");
    append(output,label("Sortie","group"));
    message=short_label("log");
    append(output,message);
    append(center,output);

    GtkWidget *dock=style(gtk_paned_new(GTK_ORIENTATION_VERTICAL),"dock");
    gtk_paned_set_end_child(GTK_PANED(body),dock);
    gtk_widget_set_size_request(dock,304,-1);
    GtkWidget *tree=box(true,2);
    gtk_paned_set_start_child(GTK_PANED(dock),tree);
    gtk_paned_set_resize_end_child(GTK_PANED(dock),FALSE);
    append(tree,label("Explorateur","panel"));
    find=gtk_search_entry_new();
    g_object_set(find,"placeholder-text","Rechercher un objet",NULL);
    append(tree,find);
    g_signal_connect(find,"search-changed",G_CALLBACK(filter),NULL);
    append(tree,label("  ⌄   Workspace","group"));
    rows=box(true,0);
    append(tree,scroll(rows,false));
    bars[5]=box(true,0);
    append(tree,bars[5]);

    GtkWidget *bottom=box(true,0);
    gtk_paned_set_end_child(GTK_PANED(dock),bottom);
    origin=short_label("panel");
    append(bottom,origin);
    props=style(box(true,6),"inspector");
    GtkWidget *prop_scroll=scroll(props,false);
    gtk_widget_set_size_request(prop_scroll,-1,244);
    append(bottom,prop_scroll);
    for(int i=0;i<7;i++) {
        if(i==0 || i==1 || i==4) {
            append(props,label(i==0 ? "Nom" : i==1 ? "Position   ·   X      Y      Z" : "Taille   ·   X      Y      Z","field"));
            bars[3]=box(false,4);
            append(props,bars[3]);
        }
        entries[i]=wide(gtk_entry_new());
        gtk_editable_set_width_chars(GTK_EDITABLE(entries[i]),5);
        if(i) gtk_entry_set_max_length(GTK_ENTRY(entries[i]),32);
        g_signal_connect(entries[i],"activate",G_CALLBACK(activate),GINT_TO_POINTER(18));
        append(bars[3],entries[i]);
    }
    bars[3]=box(false,6); append(props,bars[3]);
    bars[4]=box(false,3); append(props,bars[4]);
    status=style(box(false,8),"status");
    hints=short_label("hint");
    append(status,hints); append(root,status);
    listen();
    return true;
}

static char *copy_text(const uint8_t *text,size_t n) {
    return n ? g_strndup((const char*)text,n) : g_strdup("");
}
void bs_button(int32_t group,int32_t id,const uint8_t *name,size_t n,const uint8_t *icon,size_t m) {
    g_autofree char *text=copy_text(name,n);
    g_autofree char *symbol=copy_text(icon,m);
    const char *styles[]={"quick","tool","tab","swatch","apply","tree"};
    if (!id) { append(bars[group],gtk_separator_new(GTK_ORIENTATION_VERTICAL)); return; }
    GtkWidget *w=style(gtk_button_new(),styles[group]);
    buttons[id]=w;
    if (id==13) style(w,"play");
    if (id==14) style(w,"pause");
    if (id==15) style(w,"stop");
    GtkWidget *child=group==3 ? NULL : box(group==1,group==1?3:6);
    if (child) gtk_widget_set_halign(child,group==5 ? GTK_ALIGN_START : GTK_ALIGN_CENTER);
    if (group==3) {
        wide(w);
        style(w,symbol);
    } else {
        if (m) {
            GtkWidget *image=gtk_image_new_from_icon_name(symbol);
            gtk_image_set_pixel_size(GTK_IMAGE(image),group==1 ? 21 : 16);
            append(child,image);
        }
        if (group!=0 || id==13) append(child,gtk_label_new(text));
        if (group==4) wide(w);
        gtk_button_set_child(GTK_BUTTON(w),child);
    }
    gtk_widget_set_tooltip_text(w,text);
    g_signal_connect(w,"clicked",G_CALLBACK(activate),GINT_TO_POINTER(id));
    append(bars[group],w);
}
void bs_show(void) {
    gtk_window_present(win);
    gtk_widget_grab_focus(canvas);
}
void bs_row(int32_t id,bool selected,const uint8_t *text,size_t n) {
    if (!id) {
        GtkWidget *child;
        while ((child=gtk_widget_get_first_child(rows))) gtk_box_remove(GTK_BOX(rows),child);
        return;
    }
    g_autofree char *name=copy_text(text,n);
    GtkWidget *button=style(gtk_button_new(),"tree");
    if(selected) style(button,"active");
    GtkWidget *child=box(false,7);
    append(child,gtk_image_new_from_icon_name("insert-object-symbolic"));
    GtkWidget *part=short_label("part");
    gtk_label_set_text(GTK_LABEL(part),name);
    append(child,part);
    gtk_widget_set_tooltip_text(button,name);
    gtk_button_set_child(GTK_BUTTON(button),child);
    g_signal_connect(button,"clicked",G_CALLBACK(activate),GINT_TO_POINTER(1000+id));
    append(rows,button);
}
void bs_set(int32_t field,const uint8_t *text,size_t n) {
    g_autofree char *s=copy_text(text,n);
    if (field<7) gtk_editable_set_text(GTK_EDITABLE(entries[field]),s);
    else if (field==7) {
        replacing=TRUE;
        gtk_text_buffer_set_text(buffer,s,-1);
        replacing=FALSE;
    } else {
        GtkWidget *w=field==8?message:field==9?title:field==10?hints:origin;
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
    else text=current.path;
    size_t n=text ? strlen(text) : 0;
    if(n && n<=cap) memcpy(out,text,n);
    return n;
}
static void active(GtkWidget *w,bool enabled) {
    if(enabled) style(w,"active"); else gtk_widget_remove_css_class(w,"active");
}
void bs_refresh(int32_t next,int32_t selected_tool,bool selected,bool code,bool grid) {
    if(mode!=next) {
        if(timer) { g_source_remove(timer); timer=0; }
        keys=0; last_tick=g_get_monotonic_time();
        if(next==1) timer=g_timeout_add(16,tick,NULL);
    }
    mode=next; tool=selected_tool; page=code;
    for(int i=1;i<32;i++) {
        if(!buttons[i]) continue;
        bool enable=mode==0;
        if(i==16 || i==19) enable=true;
        if(i==10 || i==11 || i==18 || i==28) enable=selected && !mode;
        if(i==13) enable=mode!=1;
        if(i==14) enable=mode==1;
        if(i==15) enable=mode!=0;
        gtk_widget_set_sensitive(buttons[i],enable);
        active(buttons[i],i==tool || i==(page ? 17 : 16) || (i==19 && grid));
    }
    gtk_widget_set_sensitive(props,selected && !mode);
    gtk_widget_set_sensitive(rows,!mode);
    filter(GTK_SEARCH_ENTRY(find),NULL);
    gtk_stack_set_visible_child_name(GTK_STACK(stack),page ? "source" : "scene");
}
void bs_focus(void) { gtk_widget_grab_focus(page ? script : canvas); }
void bs_redraw(void) { gtk_widget_queue_draw(canvas); }
void bs_dialog(int32_t kind) { bs_choose(win,kind,kind==41 ? "Place.rbxlx" : NULL); }
int32_t bs_next(int32_t *value,float *x,float *y) {
    while (g_queue_is_empty(&queue)) g_main_context_iteration(NULL,TRUE);
    Input *ev=g_queue_pop_head(&queue);
    g_free(current.path); current=*ev; g_free(ev);
    *value=current.value; *x=current.x; *y=current.y;
    return current.kind;
}
void bs_quit(void) {
    if (timer) g_source_remove(timer);
    g_free(script_status); g_free(updates);
    gtk_window_destroy(win);
    g_free(current.path);
    while(!g_queue_is_empty(&queue)) {
        Input *ev=g_queue_pop_head(&queue);
        g_free(ev->path); g_free(ev);
    }
}

#include "exercise.h"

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
