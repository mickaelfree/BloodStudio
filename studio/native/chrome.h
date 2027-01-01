// SPDX-License-Identifier: GPL-3.0-only
// GTK widgets for the desktop commands declared in menus.blood and ribbon.blood.
#include "tabler.h"

// Script tools of an open Roblox game. Same numbers as actions.blood. Up to
// SCRIPT_BUTTONS they are menu commands, from SCRIPT_RUNS answers of studio.
enum { SCRIPT_SUMMARY=129, SCRIPT_COMMAND=130, SCRIPT_TO_BLOOD=132, SCRIPT_TO_LUAU=133, SCRIPT_SEARCH=134,
       SCRIPT_BUTTONS=135, SCRIPT_OPEN=137, SCRIPT_ERROR=139, SCRIPT_BUSY=140, SCRIPT_DELETE=141 };
static GSList *script_buttons;
static GtkWidget *script_summary;
void bs_script_event(int what,const char *text);

extern void bs_launcher(GtkWindow *win);
extern void bs_agents(GtkWindow *win);
extern void bs_publish(GtkWindow *win,const uint8_t *xml,size_t len);
GtkWindow *bs_owner(void) { return win; }
void bs_open_publish(const uint8_t *xml,size_t len) { bs_publish(win,xml,len); }

static GtkWidget *profile_button;
static GtkWidget *menu_strip, *menu_items, *tab_strip, *ribbons, *ribbon_view;
static GtkWidget *side[4], *split[4], *services, *workspace_button, *server_button;
static GtkWidget *log_rows, *log_filter, *property_filter, *groups[4], *script_query;
static GtkWidget *tabs[6];
static GSList *instances[COMMANDS];
static int tab_count;
static bool jump_line, show_workspace, show_server;

static GtkWidget *size(GtkWidget *w,int x,int y) {
    gtk_widget_set_size_request(w,x,y);
    return w;
}
static void visible(GtkWidget *w,bool on) { gtk_widget_set_visible(w,on); }
static bool shown(GtkWidget *w) { return gtk_widget_get_visible(w); }
static void active(GtkWidget *w,bool enabled) {
    if(enabled) style(w,"active"); else gtk_widget_remove_css_class(w,"active");
}
static GtkWidget *centered(GtkWidget *w) {
    gtk_widget_set_halign(w,GTK_ALIGN_CENTER);
    gtk_widget_set_valign(w,GTK_ALIGN_CENTER);
    return w;
}
static GtkWidget *field(const char *hint) {
    GtkWidget *w=gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(w),hint);
    gtk_editable_set_width_chars(GTK_EDITABLE(w),4);
    return w;
}
static GtkWidget *strip(GtkWidget *left,GtkWidget *middle,GtkWidget *right) {
    GtkWidget *b=gtk_center_box_new();
    gtk_center_box_set_start_widget(GTK_CENTER_BOX(b),left);
    gtk_center_box_set_center_widget(GTK_CENTER_BOX(b),middle);
    gtk_center_box_set_end_widget(GTK_CENTER_BOX(b),right);
    return b;
}
static GtkWidget *log_level;
// A line of a game has a level and, when a script is named, `file, tab, line`.
static void filter_line(GtkWidget *w) {
    static const char *const levels[]={NULL,"error","warn","info"};
    const char *needle=gtk_editable_get_text(GTK_EDITABLE(log_filter));
    const char *want=levels[MIN(gtk_drop_down_get_selected(GTK_DROP_DOWN(log_level)),3)];
    const char *level=g_object_get_data(G_OBJECT(w),"level");
    visible(w,(!want || !g_strcmp0(want,level ? level : "info")) &&
              (!needle[0] || g_str_match_string(needle,gtk_label_get_text(GTK_LABEL(w)),TRUE)));
}
static void filter_log(void) {
    for(GtkWidget *w=gtk_widget_get_first_child(log_rows);w;w=gtk_widget_get_next_sibling(w)) filter_line(w);
}
static void mark_line(GtkWidget *w,const char *level,const char *place) {
    g_object_set_data_full(G_OBJECT(w),"level",g_strdup(level),g_free);
    g_object_set_data_full(G_OBJECT(w),"place",g_strdup(place),g_free);
    gtk_widget_remove_css_class(w,"log-error");
    gtk_widget_remove_css_class(w,"log-warn");
    if(level && !strcmp(level,"error")) gtk_widget_add_css_class(w,"log-error");
    if(level && !strcmp(level,"warn")) gtk_widget_add_css_class(w,"log-warn");
    gtk_widget_set_cursor_from_name(w,place ? "pointer" : NULL);
    gtk_widget_set_tooltip_text(w,place ? "Ouvrir ce script" : NULL);
}
static void open_place(GtkWidget *w) {
    const char *place=g_object_get_data(G_OBJECT(w),"place");
    if(place) bs_script_event(136,place); // SCRIPT_OPEN_AT
}
static void line_clicked(GtkGestureClick *g,int count,double x,double y,gpointer data) {
    (void)count; (void)x; (void)y; (void)data;
    GtkWidget *w=gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(g));
    // A drag that selected text is not a click.
    if(!gtk_label_get_selection_bounds(GTK_LABEL(w),NULL,NULL)) open_place(w);
}
static void line_opens(GtkWidget *w) {
    GtkGesture *click=gtk_gesture_click_new();
    gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(click),GTK_PHASE_CAPTURE);
    g_signal_connect(click,"released",G_CALLBACK(line_clicked),NULL);
    gtk_widget_add_controller(w,GTK_EVENT_CONTROLLER(click));
}
static void write_log_at(const char *s,const char *level,const char *file,const char *at) {
    if (*gtk_label_get_text(GTK_LABEL(message))) {
        GtkWidget *line=label(gtk_label_get_text(GTK_LABEL(message)),"log");
        gtk_label_set_selectable(GTK_LABEL(line),TRUE);
        gtk_label_set_wrap(GTK_LABEL(line),TRUE);
        gtk_label_set_wrap_mode(GTK_LABEL(line),PANGO_WRAP_WORD_CHAR);
        gtk_label_set_max_width_chars(GTK_LABEL(line),1);
        mark_line(line,g_object_get_data(G_OBJECT(message),"level"),g_object_get_data(G_OBJECT(message),"place"));
        line_opens(line);
        filter_line(line);
        gtk_box_insert_child_after(GTK_BOX(log_rows),line,message);
        GtkWidget *excess=gtk_widget_get_next_sibling(line);
        for(int i=0;i<298 && excess;i++) excess=gtk_widget_get_next_sibling(excess);
        if(excess) gtk_box_remove(GTK_BOX(log_rows),excess);
    }
    gtk_label_set_text(GTK_LABEL(message),s);
    g_autofree char *place=file && *file && project_view ? g_strdup_printf("%s\t%s",file,at) : NULL;
    mark_line(message,level,place);
    filter_line(message);
}
static void write_log(const char *s) { write_log_at(s,NULL,NULL,NULL); }
static void dock_state(void);
void bs_publish_status(const char *s) {
    visible(output,true);
    dock_state();
    gtk_editable_set_text(GTK_EDITABLE(log_filter),"");
    gtk_drop_down_set_selected(GTK_DROP_DOWN(log_level),0);
    write_log(s);
}
static void dock_state(void) {
    for(int i=0;i<4;i++)
        for(GSList *link=instances[60+i];link;link=link->next)
            active(link->data,shown(side[i]));
    visible(split[3],shown(side[2])||shown(side[3]));
    if (dock_pages) visible(dock_pages,binary_dock || shown(split[3]));
}
static void layout(void) {
    int w=gtk_widget_get_width(GTK_WIDGET(win)),h=gtk_widget_get_height(GTK_WIDGET(win));
    if(!w) w=1360;
    if(!h) h=781;
    for(int i=0;i<4;i++) visible(side[i],TRUE);
    visible(ribbon_view,TRUE);
    visible(status,TRUE);
    dock_state();
    gtk_paned_set_position(GTK_PANED(split[0]),MAX(180,w/5-1));
    gtk_paned_set_position(GTK_PANED(split[1]),MAX(250,w-w/5-1-262));
    gtk_paned_set_position(GTK_PANED(split[2]),MAX(200,h-302));
    gtk_paned_set_position(GTK_PANED(split[3]),MAX(110,(h-149)*288/632));
}
static void locate(GtkEntry *entry,gpointer data) {
    (void)data;
    const char *q=gtk_editable_get_text(GTK_EDITABLE(entry));
    if(!*q) return;
    GtkTextIter start,end,at;
    gtk_text_buffer_get_iter_at_mark(buffer,&at,gtk_text_buffer_get_insert(buffer));
    if(jump_line) {
        char *tail;
        gint64 line=g_ascii_strtoll(q,&tail,10);
        if(*tail || line<1 || line>gtk_text_buffer_get_line_count(buffer)) {
            write_log("Line number outside Main.luau."); return;
        }
        gtk_text_buffer_get_iter_at_line(buffer,&start,(int)line-1);
        gtk_text_buffer_place_cursor(buffer,&start);
    } else {
        GtkTextSearchFlags flags=GTK_TEXT_SEARCH_CASE_INSENSITIVE|GTK_TEXT_SEARCH_TEXT_ONLY;
        if(!gtk_text_iter_forward_search(&at,q,flags,&start,&end,NULL)) {
            gtk_text_buffer_get_start_iter(buffer,&at);
            if(!gtk_text_iter_forward_search(&at,q,flags,&start,&end,NULL)) {
                write_log("No matches in Main.luau."); return;
            }
        }
        gtk_text_buffer_select_range(buffer,&end,&start);
    }
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(script),&start,0.12,FALSE,0,0);
}
static void expand(bool server,bool on) {
    GtkWidget *button=server ? server_button : workspace_button;
    if(server) show_server=on; else show_workspace=on;
    visible(server ? bars[5] : rows,on);
    GtkWidget *arrow=gtk_widget_get_first_child(gtk_button_get_child(GTK_BUTTON(button)));
    gtk_label_set_text(GTK_LABEL(arrow),on ? "▾" : "▸");
}
void bs_fresh(void) {
    expand(false,false);
    expand(true,false);
    visible(bars[2],false);
    visible(script_query,false);
    gtk_editable_set_text(GTK_EDITABLE(find),"");
    gtk_editable_set_text(GTK_EDITABLE(property_filter),"");
}
static void request(int id) {
    if (id>=SCRIPT_COMMAND) { if (project_view) bs_script_event(id,""); return; }
    if (binary_dock && !docked_command(id)) return;
    if (binary_dock && id==90) { bs_close_binary(); return; }
    if((id==4 || id==5) && page) {
        if(id==4 && gtk_text_buffer_get_can_undo(buffer)) gtk_text_buffer_undo(buffer);
        if(id==5 && gtk_text_buffer_get_can_redo(buffer)) gtk_text_buffer_redo(buffer);
        gtk_widget_grab_focus(script);
    } else if(id>=60 && id<=63) {
        GtkWidget *w=side[id-60]; visible(w,!shown(w)); dock_state();
    } else if(id==64) visible(ribbon_view,!shown(ribbon_view));
    else if(id==65) {
        if(gtk_window_is_fullscreen(win)) gtk_window_unfullscreen(win); else gtk_window_fullscreen(win);
    } else if(id==66) visible(status,!shown(status));
    else if(id==67) layout();
    else if(id==68) { visible(side[0],true); dock_state(); }
    else if(id==69) {
        visible(side[3],true); dock_state();
        gtk_editable_set_text(GTK_EDITABLE(property_filter),"Color");
        gtk_widget_grab_focus(buttons[21]);
    } else if(id==70 || id==71) {
        jump_line=id==71;
        gtk_entry_set_placeholder_text(GTK_ENTRY(script_query),jump_line?"Go to Line  ·  Enter":"Find in Main  ·  Enter for next");
        gtk_editable_set_text(GTK_EDITABLE(script_query),"");
        visible(script_query,true);
        post(17,0,0,0);
    } else if(id==72) expand(false,!show_workspace);
    else if(id==73) expand(true,!show_server);
    else if(id==74 || id==75) {
        GtkAlertDialog *d=gtk_alert_dialog_new(id==74?"BloodStudio":"Desktop shortcuts");
        gtk_alert_dialog_set_detail(d,id==74 ?
            "Blood editor for Roblox projects. GPL-3.0-only.\nBased on Rustudio by rustudio-org and contributors.\nTabler Icons by Paweł Kuna.\nIndependent project, unaffiliated with Roblox." :
            "Ctrl+M   Sculta\nCtrl+O   Open a local file\nCtrl+S   Save a new copy\nAlt+P   Review a Roblox upload\nCtrl+1 / 2 / 3   Select, Move, Scale\nCtrl+R   Rotate 90°\nShift + drag   Adjust height\nRight drag   Orbit\nMiddle drag   Pan\nF   Focus selection\nF5   Test a trusted script\nF7   Two local players · WASD / ZQSD + Space and arrows + Enter\nShift+F5   Stop\n\nGreyed commands are unavailable in this build.");
        gtk_alert_dialog_show(d,win); g_object_unref(d);
    } else if(id==76) {
        while(gtk_widget_get_last_child(log_rows)!=message)
            gtk_box_remove(GTK_BOX(log_rows),gtk_widget_get_last_child(log_rows));
        gtk_label_set_text(GTK_LABEL(message),"");
        mark_line(message,NULL,NULL);
    } else if(id==77) { visible(script_query,false); gtk_widget_grab_focus(script); }
    else if(id==78 || id==79) {
        GtkTextIter a,b;
        gtk_text_buffer_get_selection_bounds(buffer,&a,&b);
        if(id==78) gtk_source_view_indent_lines(GTK_SOURCE_VIEW(script),&a,&b);
        else gtk_source_view_unindent_lines(GTK_SOURCE_VIEW(script),&a,&b);
    } else if(id==80) gtk_window_minimize(win);
    else if(id==81) {
        if(gtk_window_is_maximized(win)) gtk_window_unmaximize(win); else gtk_window_maximize(win);
    } else if(id==82) { visible(bars[2],false); post(16,0,0,0); }
    else if(id==83) {
        visible(side[3],true); dock_state(); gtk_widget_grab_focus(property_filter);
    } else if(id==84) {
        visible(side[2],true); dock_state(); gtk_widget_grab_focus(find);
    } else if(id==85) bs_agents(win);
    else if(id==86) bs_launcher(win);
    else if(id==88 && !mode) open_sculta();
    else if(id==96 && !page) post(96,0,0,0);
    else if(id) post(id,0,0,0);
}
static void command_clicked(GtkWidget *w,gpointer data) {
    GtkWidget *menu=gtk_widget_get_ancestor(w,GTK_TYPE_POPOVER);
    if(menu) gtk_popover_popdown(GTK_POPOVER(menu));
    request(GPOINTER_TO_INT(data));
}
static GtkWidget *command(int id,GtkWidget *child,const char *css,const char *tip) {
    GtkWidget *button=style(gtk_button_new(),css);
    gtk_button_set_child(GTK_BUTTON(button),child);
    if(tip) g_object_set_data_full(G_OBJECT(button),"tip",g_strdup(tip),g_free);
    if(id>=SCRIPT_COMMAND) {
        script_buttons=g_slist_prepend(script_buttons,button);
        g_signal_connect(button,"clicked",G_CALLBACK(command_clicked),GINT_TO_POINTER(id));
    } else if(id>0) {
        if(!buttons[id]) buttons[id]=button;
        instances[id]=g_slist_prepend(instances[id],button);
        g_signal_connect(button,"clicked",G_CALLBACK(command_clicked),GINT_TO_POINTER(id));
        if(tip) gtk_widget_set_tooltip_text(button,tip);
    } else {
        gtk_widget_set_sensitive(button,FALSE);
        g_autofree char *reason=g_strdup_printf("%s · Pas encore disponible dans Blood Studio",tip?tip:"");
        gtk_widget_set_tooltip_text(button,reason);
    }
    return button;
}
static GtkWidget *icon_button(int id,const char *icon,int pixels,const char *tip) {
    return command(id,glyph(icon,pixels),"icon",tip);
}
static GtkWidget *popup(const char *name,GtkWidget *items,int width,int height) {
    GtkWidget *m=style(gtk_menu_button_new(),"menu");
    gtk_menu_button_set_child(GTK_MENU_BUTTON(m),label(name,"caption"));
    GtkWidget *v=scroll(items,false);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(v),height);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(v),TRUE);
    size(v,width,-1);
    GtkWidget *p=gtk_popover_new();
    gtk_popover_set_has_arrow(GTK_POPOVER(p),FALSE);
    gtk_popover_set_child(GTK_POPOVER(p),v);
    gtk_widget_set_halign(p,GTK_ALIGN_START);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(m),p);
    return m;
}
void bs_menu(const uint8_t *name,size_t n) {
    g_autofree char *text=copy_text(name,n);
    menu_items=box(true,0);
    append(menu_strip,popup(text,menu_items,316,680));
}
void bs_item(int32_t id,const uint8_t *name,size_t n,const uint8_t *key,size_t k) {
    if(!n && !id) { append(menu_items,gtk_separator_new(GTK_ORIENTATION_HORIZONTAL)); return; }
    if(id==SCRIPT_SUMMARY) {
        script_summary=style(label("","muted"),"choice");
        append(menu_items,script_summary);
        return;
    }
    g_autofree char *text=copy_text(name,n), *shortcut=copy_text(key,k);
    GtkWidget *line=box(false,4);
    append(line,wide(label(text,"caption")));
    append(line,label(shortcut,"muted"));
    append(menu_items,command(id,line,"choice",text));
}
static void switch_tab(GtkWidget *button,gpointer data) {
    (void)data;
    const char *name=gtk_button_get_label(GTK_BUTTON(button));
    gtk_stack_set_visible_child_name(GTK_STACK(ribbons),name);
    for(int i=0;i<tab_count;i++) active(tabs[i],tabs[i]==button);
    visible(ribbon_view,true);
}
void bs_tab(const uint8_t *name,size_t n) {
    if(tab_count>=6) return;
    g_autofree char *text=copy_text(name,n);
    GtkWidget *button=style(gtk_button_new_with_label(text),"ribbon-tab");
    append(tab_strip,button);
    tabs[tab_count++]=button;
    g_signal_connect(button,"clicked",G_CALLBACK(switch_tab),NULL);
    bars[1]=style(box(false,2),"ribbon");
    gtk_widget_set_halign(bars[1],GTK_ALIGN_START);
    style(bars[1],text);
    gtk_stack_add_named(GTK_STACK(ribbons),bars[1],text);
    if(tab_count==1) switch_tab(button,NULL);
    if(tab_count==6) append(tab_strip,icon_button(0,"plus",13,"Add tab"));
}
static GtkWidget *snap_box(void) {
    GtkWidget *b=box(true,3);
    gtk_widget_set_valign(b,GTK_ALIGN_CENTER);
    for(int i=0;i<2;i++) {
        GtkWidget *row=box(false,6);
        append(row,style(size(label("","tick"),14,14),"check"));
        append(row,glyph(i?"rotate-clockwise":"arrows-move",14));
        append(row,label(i?"90.0°":"1.0 studs","chip"));
        append(b,command(i?0:30,row,"snap",i?"Fixed quarter turn":"Toggle move and scale snapping"));
    }
    return b;
}
void bs_button(int32_t group,int32_t id,const uint8_t *name,size_t n,const uint8_t *icon,size_t m) {
    g_autofree char *text=copy_text(name,n), *symbol=copy_text(icon,m);
    const char *styles[]={"quick","tool","tab","swatch","apply","tree"};
    if(!n) { append(bars[group],gtk_separator_new(GTK_ORIENTATION_VERTICAL)); return; }
    if(id==30) { append(bars[group],snap_box()); return; }
    GtkWidget *child=box(group==1,group==1?1:4);
    if(group!=5) centered(child);
    if(group==1) gtk_widget_set_margin_bottom(child,1);
    if(group!=3) {
        GtkWidget *image=glyph(symbol,group==1?24:16);
        if(id==9) style(image,"violet");
        if(id==88 || id==92) style(image,"teal");
        if((id==17 && !strcmp(symbol,"file-code")) || id==27) style(image,"lime");
        if(!strcmp(symbol,"user-plus")) style(image,"orange");
        if(!strcmp(symbol,"mountain")) style(image,"teal");
        if(!strcmp(symbol,"app-window")) style(image,"pink");
        if(group==1 && tab_count==2 && !id && (!strcmp(text,"Attachment") || !strcmp(text,"Effect") ||
            !strcmp(text,"Constraint") || !strcmp(text,"Weld") || !strcmp(text,"Welds"))) style(image,"violet");
        if(group==1 && tab_count==3 && !id && strcmp(text,"Transform") && strcmp(text,"Geometric"))
            style(image,"orange");
        if(group==1 && tab_count==4 && !strstr(text,"Editor") && strcmp(text,"9-Slice") &&
            strcmp(text,"Path2D") && strcmp(text,"Textures")) style(image,"pink");
        if(group==1 && tab_count==5 && strcmp(text,"Back") && strcmp(text,"Fwd") && strcmp(text,"Watch"))
            style(image,"lime");
        if(group==1) {
            GtkWidget *square=style(size(box(false,0),34,34),"tile");
            gtk_widget_set_valign(image,GTK_ALIGN_CENTER);
            gtk_widget_set_halign(image,GTK_ALIGN_CENTER);
            gtk_widget_set_margin_start(image,5);
            append(square,image);
            if(!strcmp(symbol,"cube") || !strcmp(symbol,"box-multiple") ||
               !strcmp(symbol,"lock") || !strcmp(symbol,"geometry")) {
                GtkWidget *split_button=box(false,0);
                append(split_button,square);
                append(split_button,style(glyph("chevron-down",11),"muted"));
                append(child,centered(split_button));
                size(child,52,-1);
            } else append(child,centered(square));
        } else append(child,image);
        if(group) append(child,gtk_label_new(text));
    }
    GtkWidget *button=command(id,child,styles[group],id==28?"Rotate 90° around Y  ·  Ctrl+R":id==31?"Drag horizontally by 60 px per 90° turn  ·  Ctrl+4":
        id==SCRIPT_COMMAND?"Convertir tous les scripts du jeu en Blood":id==SCRIPT_COMMAND+1?"Convertir tous les scripts du jeu en Luau":
        id==SCRIPT_SEARCH?"Rechercher dans tous les scripts  ·  Ctrl+Maj+F":text);
    if(group==1) gtk_widget_set_hexpand(button,FALSE);
    if(group==3) style(button,symbol);
    if(group==3 || group==4) wide(button);
    if(group==5) style(button,"nested");
    if(id==13) style(button,"play");
    if(id==15) style(button,"stop");
    append(bars[group],button);
}
static GtkWidget *panel(int index,const char *name) {
    GtkWidget *dock=side[index]=style(box(true,0),"panel");
    GtkWidget *controls=box(false,0);
    append(controls,icon_button(0,"external-link",15,"Undock"));
    append(controls,icon_button(index+60,"x",16,"Close"));
    GtkWidget *heading=label(name,"heading");
    if(index==3) origin=heading;
    append(dock,style(size(strip(NULL,heading,controls),-1,24),"panel-head"));
    return dock;
}
static void toolbox(void) {
    GtkWidget *dock=panel(0,"Toolbox");
    GtkWidget *shelf=style(box(false,1),"shelf");
    const char *icons[]={"shopping-bag","layout-grid","clock","bulb"};
    const char *names[]={"Creator Store","Inventory","Recent","Creations"};
    gtk_box_set_homogeneous(GTK_BOX(shelf),TRUE);
    for(int i=0;i<4;i++) {
        GtkWidget *tab=wide(icon_button(0,icons[i],17,names[i]));
        if(!i) style(tab,"current");
        append(shelf,tab);
    }
    append(dock,shelf);
    GtkWidget *body=style(box(true,6),"local");
    append(body,centered(style(glyph("lock",38),"muted")));
    append(body,centered(label("Creator Store unavailable","lead")));
    GtkWidget *note=label("Use local blocks and scripts to build your place offline.","muted");
    gtk_label_set_wrap(GTK_LABEL(note),TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(note),26);
    gtk_label_set_justify(GTK_LABEL(note),GTK_JUSTIFY_CENTER);
    append(body,centered(note));
    GtkWidget *quick=box(false,5);
    append(quick,command(9,label("Part","caption"),"apply","Insert a block"));
    append(quick,command(17,label("Script","caption"),"apply","Edit ServerScriptService.Main"));
    gtk_widget_set_margin_top(quick,8);
    append(body,centered(quick));
    append(body,centered(command(57,label("SpawnLocation","caption"),"apply","Insert a neutral player spawn")));
    append(body,centered(command(58,label("Seat","caption"),"apply","Insert a seat for a Roblox Humanoid")));
    append(dock,scroll(body,false));
}
static void explorer(void) {
    GtkWidget *dock=panel(2,"Explorer");
    GtkWidget *bar=style(box(false,4),"filterbar");
    find=wide(field("Search"));
    append(bar,find);
    append(bar,icon_button(0,"dots",16,"Explorer options"));
    append(dock,bar);
    g_signal_connect(find,"changed",G_CALLBACK(filter),NULL);
    services=box(true,0);
    append(dock,scroll(services,false));
    gtk_widget_set_margin_top(services,4);
    rows=box(true,0);
    bars[5]=box(true,0);
    const char *names[]={"Workspace","Players","Lighting","MaterialService","ReplicatedFirst",
         "ReplicatedStorage","ServerScriptService","ServerStorage","StarterGui","StarterPack",
         "StarterPlayer","Teams","SoundService","TextChatService"};
    const char *icons[]={"world","users","bulb","texture","arrow-big-down-lines","packages",
         "server","server","layout-dashboard","backpack","user-plus","users-group","volume","messages"};
    const char *colors[]={"blue","green","gold","orange","blue","blue","green","green",
         "gold","gold","gold","pink","blue","green"};
    for(int i=0;i<14;i++) {
        int action=i==0?72:i==6?73:0;
        GtkWidget *line=box(false,3);
        append(line,size(label(action?"▸":"","muted"),10,-1));
        append(line,style(glyph(icons[i],16),colors[i]));
        GtkWidget *title=short_label("caption");
        gtk_label_set_text(GTK_LABEL(title),names[i]);
        append(line,title);
        GtkWidget *b=command(action,line,"tree",names[i]);
        append(services,b);
        if(action) {
            if(i==0) workspace_button=b; else server_button=b;
            append(services,i==0?rows:bars[5]);
            expand(i==6,false);
        }
    }
}
static void filter(GtkEditable *search,gpointer data) {
    (void)data;
    const char *pattern=gtk_editable_get_text(search);
    bool checking=*pattern!=0, found=false;
    for(GtkWidget *row=gtk_widget_get_first_child(rows);row;row=gtk_widget_get_next_sibling(row)) {
        const char *name=gtk_widget_get_tooltip_text(row);
        const char *kind=g_object_get_data(G_OBJECT(row),"part-class");
        bool match=!checking || g_str_match_string(pattern,name,TRUE) ||
                   (kind && g_str_match_string(pattern,kind,TRUE));
        visible(row,match);
        found |= match;
    }
    bool code=checking && g_str_match_string(pattern,"Main",TRUE);
    if(checking) { expand(false,found); expand(true,code); }
    for(GtkWidget *w=gtk_widget_get_first_child(services);w;w=gtk_widget_get_next_sibling(w)) {
        if(w==rows || w==bars[5]) continue;
        const char *name=gtk_widget_get_tooltip_text(w);
        GtkWidget *line=gtk_button_get_child(GTK_BUTTON(w));
        GtkWidget *caption=gtk_widget_get_last_child(line);
        if(GTK_IS_LABEL(caption)) name=gtk_label_get_text(GTK_LABEL(caption));
        visible(w,!checking || (w==workspace_button && found) || (w==server_button && code) ||
                (name && g_str_match_string(pattern,name,TRUE)));
    }
}
static const char *prop_names[]={"Name","Position   ·   X      Y      Z","Size   ·   X      Y      Z","Color"};
static void filter_properties(GtkEditable *q,gpointer data) {
    (void)data;
    const char *needle=gtk_editable_get_text(q);
    for(int i=0;i<4;i++) visible(groups[i],!*needle || g_str_match_string(needle,prop_names[i],TRUE));
}
static void properties(void) {
    GtkWidget *dock=panel(3,"Properties");
    property_filter=style(field("Filter Properties (Ctrl+Shift+P)"),"property-filter");
    append(dock,property_filter);
    props=style(box(true,6),"inspector");
    for(int i=0;i<4;i++) {
        groups[i]=box(true,3);
        append(groups[i],label(prop_names[i],"muted"));
        bars[3]=box(false,4);
        append(groups[i],bars[3]);
        append(props,groups[i]);
        for(int j=0;j<(i==0?1:i==3?0:3);j++) {
            int k=i==0?0:1+(i-1)*3+j;
            entries[k]=wide(field(""));
            if(k) gtk_entry_set_max_length(GTK_ENTRY(entries[k]),32);
            g_signal_connect(entries[k],"activate",G_CALLBACK(activate),GINT_TO_POINTER(18));
            append(bars[3],entries[k]);
        }
    }
    bars[4]=box(false,3);
    append(props,bars[4]);
    append(dock,scroll(props,false));
    g_signal_connect(property_filter,"changed",G_CALLBACK(filter_properties),NULL);
}
static void output_dock(void) {
    output=panel(1,"Output");
    GtkWidget *bar=style(box(false,4),"filterbar");
    log_level=gtk_drop_down_new_from_strings((const char *const[]){"All Messages","Errors","Warnings","Output",NULL});
    gtk_widget_set_tooltip_text(log_level,"Message types");
    append(bar,style(log_level,"levels"));
    append(bar,command(0,label("All Contexts  ▾","caption"),"chip","Contexts"));
    append(bar,wide(box(false,0)));
    log_filter=size(field("Filter..."),240,-1);
    append(bar,log_filter);
    append(bar,icon_button(76,"trash",16,"Clear Output"));
    append(bar,icon_button(0,"settings",16,"Output settings"));
    append(output,bar);
    log_rows=style(box(true,1),"logs");
    message=label("","log");
    gtk_label_set_selectable(GTK_LABEL(message),TRUE);
    gtk_label_set_wrap(GTK_LABEL(message),TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(message),PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(message),1);
    append(log_rows,message);
    line_opens(message);
    g_autoptr(GtkCssProvider) css=gtk_css_provider_new();
    static const char look[]=".shell .log-error {color:#ff8b8b;} .shell .log-warn {color:#f7b955;}"
        ".shell .levels > button {padding:0 6px; min-height:20px; font-size:12px;}";
#if GTK_CHECK_VERSION(4,12,0)
    gtk_css_provider_load_from_string(css,look);
#else
    gtk_css_provider_load_from_data(css,look,-1);
#endif
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),GTK_STYLE_PROVIDER(css),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION+1);
    append(output,scroll(log_rows,false));
    g_signal_connect(log_filter,"changed",G_CALLBACK(filter_log),NULL);
    g_signal_connect(log_level,"notify::selected",G_CALLBACK(filter_log),NULL);
}
static GtkWidget *document(void) {
    GtkWidget *holder=document_box=style(box(true,0),"document");
    bars[2]=box(false,2);
    visible(bars[2],false);
    append(holder,bars[2]);
    stack=wide(gtk_stack_new());
    gtk_widget_set_vexpand(stack,TRUE);
    append(holder,stack);
    canvas=gtk_drawing_area_new();
    gtk_widget_set_focusable(canvas,TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(canvas),bs_paint,NULL,NULL);
    gtk_stack_add_named(GTK_STACK(stack),canvas,"scene");
    GtkWidget *source=box(true,0);
    script_query=field("");
    visible(script_query,false);
    g_signal_connect(script_query,"activate",G_CALLBACK(locate),NULL);
    append(source,script_query);
    GtkWidget *view=editor();
    gtk_widget_set_vexpand(view,TRUE);
    append(source,view);
    gtk_stack_add_named(GTK_STACK(stack),source,"source");
    return holder;
}
static GtkWidget *pane(int index,GtkWidget *a,GtkWidget *b) {
    GtkWidget *w=split[index]=gtk_paned_new(index<2?GTK_ORIENTATION_HORIZONTAL:GTK_ORIENTATION_VERTICAL);
    GtkPaned *p=GTK_PANED(w);
    gtk_paned_set_start_child(p,a);
    gtk_paned_set_end_child(p,b);
    gtk_paned_set_resize_start_child(p,index!=0);
    gtk_paned_set_resize_end_child(p,index==0 || index==3);
    gtk_paned_set_shrink_start_child(p,FALSE);
    gtk_paned_set_shrink_end_child(p,FALSE);
    return w;
}
static GtkWidget *run_menu(void) {
    GtkWidget *items=box(true,0);
    append(items,command(13,label("Test                         F5","caption"),"choice","Start test"));
    append(items,command(0,label("Test Here","caption"),"choice","Test Here"));
    append(items,command(0,label("Run                          F8","caption"),"choice","Run"));
    append(items,command(95,label("Two local players   F7","caption"),"choice","WASD / ZQSD + Space and arrows + Enter"));
    GtkWidget *menu=popup("Test         ▾",items,175,200);
    gtk_widget_set_valign(menu,GTK_ALIGN_CENTER);
    return style(size(menu,80,19),"run-menu");
}
static void top(GtkWidget *root) {
    menu_strip=box(false,0);
    append(menu_strip,style(size(glyph("droplet",18),29,18),"brand"));
    GtkWidget *controls=box(false,0);
    append(controls,icon_button(80,"minus",15,"Minimize"));
    append(controls,icon_button(81,"square",13,"Maximize"));
    append(controls,icon_button(90,"x",17,"Close"));
    title=label("BloodStudio","caption");
    gtk_label_set_ellipsize(GTK_LABEL(title),PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_max_width_chars(GTK_LABEL(title),38);
    GtkWidget *handle=gtk_window_handle_new();
    gtk_window_handle_set_child(GTK_WINDOW_HANDLE(handle),strip(menu_strip,title,controls));
    append(root,style(size(handle,-1,33),"header"));
    bars[0]=box(false,0);
    append(bars[0],run_menu());
    tab_strip=box(false,4);
    GtkWidget *extras=style(box(false,6),"extras");
    const char *names[]={"✧ Assistant","● File Sync","● MCP","Collaborate"};
    for(int i=0;i<4;i++) append(extras,command(i==2?85:0,label(names[i],"caption"),"chip",i==2?"MCP · Create or compare isolated Rojo copies":names[i]));
    const char *icons[]={"share","users-group","bell"};
    for(int i=0;i<3;i++) append(extras,icon_button(0,icons[i],16,"Online services"));
    profile_button=bs_account_button(win,glyph("user-circle",17));
    append(extras,profile_button);
    GtkWidget *bar=test_bar=strip(bars[0],tab_strip,extras);
    append(root,style(size(bar,-1,33),"test-bar"));
    ribbons=gtk_stack_new();
    gtk_stack_set_hhomogeneous(GTK_STACK(ribbons),FALSE);
    ribbon_view=style(scroll(ribbons,true),"ribbon-view");
    append(root,size(ribbon_view,-1,59));
}
static gboolean script_key(GtkEventControllerKey *c,guint key,guint code,GdkModifierType state,gpointer data) {
    (void)c; (void)code; (void)data;
    if(!project_view || !(state&GDK_CONTROL_MASK) || !(state&GDK_SHIFT_MASK) || (state&GDK_ALT_MASK)) return FALSE;
    key=gdk_keyval_to_lower(key);
    int id=key==GDK_KEY_f?SCRIPT_SEARCH:key==GDK_KEY_b?SCRIPT_TO_BLOOD:key==GDK_KEY_l?SCRIPT_TO_LUAU:0;
    if(id) bs_script_event(id,"");
    return id!=0;
}
static GtkWidget *full_buttons(void); // full_view.h
static void desktop(void) {
    GtkEventController *script_keys=gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(script_keys,GTK_PHASE_CAPTURE);
    g_signal_connect(script_keys,"key-pressed",G_CALLBACK(script_key),NULL);
    gtk_widget_add_controller(GTK_WIDGET(win),script_keys);
    gtk_window_set_default_size(win,1360,781);
    GtkWidget *empty=box(false,0);
    gtk_window_set_titlebar(win,empty);
    gtk_widget_set_visible(empty,FALSE);
    GtkWidget *root=style(box(true,0),"shell");
    gtk_window_set_child(win,root);
    top(root);
    toolbox();
    explorer();
    properties();
    output_dock();
    GtkWidget *middle=pane(2,document(),output);
    GtkWidget *right=pane(3,side[2],side[3]);
    dock_pages=gtk_stack_new();
    gtk_stack_set_hhomogeneous(GTK_STACK(dock_pages),FALSE);
    gtk_stack_set_vhomogeneous(GTK_STACK(dock_pages),FALSE);
    gtk_stack_add_named(GTK_STACK(dock_pages),right,"editable");
    GtkWidget *body=pane(0,side[0],pane(1,middle,dock_pages));
    gtk_widget_set_vexpand(body,TRUE);
    append(root,body);
    status=style(size(box(false,8),-1,24),"status");
    hints=short_label("hint");
    append(status,hints); append(status,full_buttons()); append(root,status);
    layout();
}

static bool restore_query;
static bool query_focused(void) {
    GtkWidget *focus = gtk_window_get_focus(win);
    return focus && (focus==script_query || gtk_widget_is_ancestor(focus,script_query));
}

// Both stacks retain the original document and panel widgets. Hide the
// editable page without replacing its text, undo history or selection.
GtkWidget *bs_mount_binary(GtkWidget *bar, GtkWidget *dock) {
    if (binary_dock) { remounting=true; bs_unmount_binary(); remounting=false; }
    binary_dock=dock;
    binary_bar=bar;
    prior_tabs=shown(bars[2]);
    restore_query=page && shown(script_query) && query_focused();
    visible(bars[2],false);
    keys=0;
    gtk_event_controller_set_propagation_phase(scene_drag,GTK_PHASE_NONE);
    gtk_event_controller_set_propagation_phase(scene_wheel,GTK_PHASE_NONE);
    gtk_widget_set_sensitive(menu_strip,FALSE);
    gtk_widget_set_sensitive(test_bar,FALSE);
    gtk_widget_set_sensitive(ribbon_view,FALSE);
    gtk_widget_set_sensitive(side[0],FALSE);
    gtk_box_prepend(GTK_BOX(document_box),bar);
    gtk_stack_add_named(GTK_STACK(dock_pages),dock,"binary");
    visible(dock_pages,true);
    gtk_stack_set_visible_child(GTK_STACK(dock_pages),dock);
    gtk_stack_set_visible_child(GTK_STACK(stack),code_shown ? code_page : canvas);
    return canvas;
}

GtkWidget *bs_binary_dock(void) { return binary_dock; }
extern void bs_binary_disconnect(GtkWidget *dock);

void bs_unmount_binary(void) {
    if (!binary_dock) return;
    if (!remounting) bs_project_view(false);
    bs_binary_disconnect(binary_dock);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(canvas),bs_paint,NULL,NULL);
    gtk_event_controller_set_propagation_phase(scene_drag,GTK_PHASE_BUBBLE);
    gtk_event_controller_set_propagation_phase(scene_wheel,GTK_PHASE_BUBBLE);
    gtk_widget_set_sensitive(menu_strip,TRUE);
    gtk_widget_set_sensitive(test_bar,TRUE);
    gtk_widget_set_sensitive(ribbon_view,TRUE);
    gtk_widget_set_sensitive(side[0],TRUE);
    gtk_box_remove(GTK_BOX(document_box),binary_bar);
    gtk_stack_remove(GTK_STACK(dock_pages),binary_dock);
    binary_dock=binary_bar=NULL;
    post(105,0,0,0); // Release the Blood preview unless a new dock has opened.
    dock_state();
    if (shown(split[3])) gtk_stack_set_visible_child(GTK_STACK(dock_pages),split[3]);
    visible(bars[2],prior_tabs);
    gtk_stack_set_visible_child_name(GTK_STACK(stack),page ? "source" : "scene");
    gtk_widget_queue_draw(canvas);
    GtkWidget *target = restore_query && shown(script_query) ? script_query : script;
    if (page && target==script_query) gtk_entry_grab_focus_without_selecting(GTK_ENTRY(script_query));
    else gtk_widget_grab_focus(page ? target : canvas);
}

// Script tools. Blood decides. An event of the script tools travels as the
// answer of a studio command with a negative number, which every view lets through.
extern int32_t bs_next(int32_t *value,float *x,float *y);
extern void bs_refresh(int32_t next,int32_t tool,bool selected,bool code,bool grid,bool snap,bool pasted);
extern bool bs_project_run(int32_t kind,const uint8_t *root,size_t rn,const uint8_t *verb,size_t vn);
extern void bs_project_test(const uint8_t *folder,size_t len);
static GtkWidget *code_view; // Defined in project.h with the code page.
static GtkWidget *code_chip, *code_turn, *code_note;
static bool converting;
static int builds;

void bs_script_event(int what,const char *text) {
    bs_path(122,text);
    ((Input *)g_queue_peek_tail(&queue))->value=-what;
}

int32_t bs_script_command(void) { return -current.value; }

int32_t bs_next_command(int32_t *value,float *x,float *y) {
    for(;;) {
        int32_t kind=bs_next(value,x,y);
        if(kind==122) {
            if(*value<0) return SCRIPT_COMMAND;
            if(*value==BS_RUN_EDIT) {
                if(builds) builds--;
                // After project.blood has put a refused file back.
                bs_script_event(SCRIPT_ERROR,current.path ? current.path : "");
            }
            return kind;
        }
        if(converting && kind==121) continue; // The next periodic update will do.
        // studio is rewriting src/: nothing else may write or send it.
        int instead=converting && (kind==97 || kind==98 || (kind>=123 && kind<=127)) ? SCRIPT_BUSY :
                    kind==127 ? SCRIPT_OPEN : kind==124 ? SCRIPT_DELETE : 0;
        if(!instead) return kind;
        current.value=*value=-instead;
        return SCRIPT_COMMAND;
    }
}

bool bs_studio_run(int32_t kind,const uint8_t *root,size_t rn,const uint8_t *verb,size_t vn) {
    bool ok=bs_project_run(kind,root,rn,verb,vn);
    if(ok && kind==BS_RUN_EDIT) builds++;
    return ok;
}

bool bs_building(void) { return converting || builds>0; }

void bs_converting(bool on) {
    converting=on;
    if(code_view) gtk_text_view_set_editable(GTK_TEXT_VIEW(code_view),!on);
}

// Below zero, so the command never sees a key.
bool bs_tool_run(int32_t kind,const uint8_t *root,size_t rn,const uint8_t *verb,size_t vn,
                 const uint8_t *target,size_t tn,bool luau) {
    g_autofree char *dir=copy_text(root,rn), *word=copy_text(verb,vn), *path=copy_text(target,tn);
    const char *args[]={word,path,luau ? "--to" : NULL,"luau",NULL};
    return bs_run_studio(-kind,args,dir,NULL);
}

static void explain(GtkWidget *w,const char *reason) {
    if(g_object_get_data(G_OBJECT(w),"why")==reason) return;
    g_object_set_data(G_OBJECT(w),"why",(gpointer)reason);
    const char *tip=g_object_get_data(G_OBJECT(w),"tip");
    g_autofree char *text=reason ? g_strdup_printf("%s · %s",tip ? tip : "",reason) : g_strdup(tip);
    gtk_widget_set_tooltip_text(w,text);
}

static const char *why_disabled(int id) {
    if(project_view && !docked_command(id)) return "Indisponible quand un jeu Roblox est ouvert";
    if(id==98) return "Ouvrez d’abord un jeu Roblox : File → Open from File → studio.game";
    if(id==14 || id==15) return "Aucun test en cours";
    if(mode) return id==13 ? "Le test est déjà en cours" : "Arrêtez d’abord le test (Maj+F5)";
    if(page && id<60) return "Revenez d’abord à l’onglet Scene";
    if(id==47 || id==48) return "Copiez d’abord un bloc";
    if(id==78 || id==79) return "Ouvrez d’abord Main.luau";
    if(id==96) return "Revenez d’abord à l’onglet Scene";
    return "Choisissez d’abord un bloc";
}

void bs_refresh_reasons(int32_t next,int32_t selected_tool,bool selected,bool code,bool grid,bool snap,bool pasted) {
    bs_refresh(next,selected_tool,selected,code,grid,snap,pasted);
    for(int i=1;i<COMMANDS;i++)
        for(GSList *link=instances[i];link;link=link->next)
            explain(link->data,gtk_widget_get_sensitive(link->data) ? NULL : why_disabled(i));
}

void bs_scripts(bool on,const uint8_t *summary,size_t n) {
    static const char closed[]="Ouvrez d’abord un jeu Roblox : File → Open from File → studio.game";
    g_autofree char *text=copy_text(summary,n);
    gtk_label_set_text(GTK_LABEL(script_summary),on ? text : "Ouvrez d’abord un jeu Roblox (studio.game)");
    for(GSList *link=script_buttons;link;link=link->next) {
        gtk_widget_set_sensitive(link->data,on);
        explain(link->data,on ? NULL : closed);
    }
    gtk_widget_set_sensitive(profile_button,!on);
    // The Toolbox only fills the built-in scene: leave its room to the game.
    // Home and the others have no command for it: show the Script tab.
    static bool project_layout,had_toolbox;
    static GtkWidget *last_tab;
    if(on!=project_layout) {
        for(int i=0;on && i<tab_count;i++) if(gtk_widget_has_css_class(tabs[i],"active")) last_tab=tabs[i];
        bool folded=!shown(ribbon_view);
        g_signal_emit_by_name(on ? tabs[4] : last_tab,"clicked");
        if(folded) visible(ribbon_view,false);
        if(on) had_toolbox=shown(side[0]);
        visible(side[0],!on && had_toolbox);
        project_layout=on;
        dock_state();
    }
    if(!on || !binary_dock) return;
    // The Script tab works on the open game. Other commands say why they do not.
    gtk_widget_set_sensitive(test_bar,TRUE);
    gtk_widget_set_sensitive(ribbon_view,TRUE);
}

// Colors for exact Blood, docs/CONVERSION.md. GtkSourceView reads a folder: the
// text goes through a private one, so the editor works from any place.
static const char blood_language[]=
"<?xml version='1.0' encoding='UTF-8'?>"
"<language id='blood-exact' name='Blood' version='2.0' _section='Source'>"
"<metadata><property name='line-comment-start'>//</property></metadata><styles>"
"<style id='comment' name='Comment' map-to='def:comment'/><style id='header' name='Header' map-to='def:preprocessor'/>"
"<style id='string' name='String' map-to='def:string'/><style id='escape' name='Escape' map-to='def:special-char'/>"
"<style id='keyword' name='Keyword' map-to='def:keyword'/><style id='value' name='Value' map-to='def:special-constant'/>"
"<style id='type' name='Type' map-to='def:type'/><style id='number' name='Number' map-to='def:decimal'/>"
"<style id='function' name='Function' map-to='def:function'/></styles><definitions><context id='blood-exact'><include>"
"<context id='header' style-ref='header' end-at-line-end='true'><start>//!</start></context>"
"<context id='comment' style-ref='comment' end-at-line-end='true'><start>//</start></context>"
"<context id='string' style-ref='string'><start>\"</start><end>\"</end><include>"
"<context id='escape' style-ref='escape'><match>\\\\(u\\{[0-9A-Fa-f]*\\}|x[0-9A-Fa-f]{2}|.)|\\$\\$|\\$[A-Za-z_][A-Za-z0-9_]*</match></context>"
"<context id='inside' style-inside='true'><start>\\$\\{</start><end>\\}</end><include>"
"<context ref='string'/><context ref='number'/><context ref='keyword'/><context ref='value'/></include></context>"
"</include></context>"
"<context id='keyword' style-ref='keyword'><keyword>namespace</keyword><keyword>pub</keyword><keyword>fn</keyword>"
"<keyword>let</keyword><keyword>if</keyword><keyword>else</keyword><keyword>while</keyword><keyword>loop</keyword>"
"<keyword>until</keyword><keyword>for</keyword><keyword>in</keyword><keyword>return</keyword><keyword>break</keyword>"
"<keyword>continue</keyword></context>"
"<context id='value' style-ref='value'><keyword>true</keyword><keyword>false</keyword><keyword>self</keyword><keyword>luau</keyword></context>"
"<context id='type' style-ref='type'><keyword>f64</keyword><keyword>str</keyword><keyword>bool</keyword><keyword>any</keyword>"
"<keyword>Option</keyword><keyword>Vec</keyword><keyword>Table</keyword></context>"
"<context id='number' style-ref='number'><match>\\b(0[xX][0-9A-Fa-f_]+|0[bB][01_]+|[0-9][0-9_]*(\\.[0-9][0-9_]*)?([eE][+-]?[0-9]+)?)\\b</match></context>"
"<context id='function' style-ref='function'><match>\\b[A-Za-z_][A-Za-z0-9_]*(?=\\()</match></context>"
"</include></context></definitions></language>";

static GtkSourceLanguage *blood_source(void) {
    static GtkSourceLanguageManager *languages; // Owns the language.
    static GtkSourceLanguage *blood;
    static GtkSourceBuffer *keeper;
    if(languages) return keeper ? blood : NULL;
    languages=gtk_source_language_manager_new();
    g_autofree char *dir=g_dir_make_tmp("bloodstudio-XXXXXX",NULL);
    if(!dir) return NULL;
    g_autofree char *file=g_build_filename(dir,"blood-exact.lang",NULL);
    if(g_file_set_contents(file,blood_language,-1,NULL)) {
        gtk_source_language_manager_prepend_search_path(languages,dir);
        blood=gtk_source_language_manager_get_language(languages,"blood-exact");
        // A buffer reads the rules and keeps them: this one never goes away.
        if(blood) keeper=gtk_source_buffer_new_with_language(blood);
        remove(file);
    }
    remove(dir);
    return keeper ? blood : NULL;
}

static void code_mark(int line,const char *text) {
    GtkTextIter start,end;
    GtkTextTag *tag=gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(code_text),"script-error");
    gtk_text_buffer_get_bounds(code_text,&start,&end);
    gtk_text_buffer_remove_tag(code_text,tag,&start,&end);
    visible(code_note,*text!=0);
    if(!*text) return;
    g_autofree char *note=line>0 ? g_strdup_printf("Ligne %d : %s",line,text) : g_strdup(text);
    gtk_label_set_text(GTK_LABEL(code_note),note);
    if(line<1) return;
    // An error at the end of the text may be given one line too far.
    gtk_text_buffer_get_iter_at_line(code_text,&start,MIN(line,gtk_text_buffer_get_line_count(code_text))-1);
    while(!gtk_text_iter_ends_line(&start) && g_unichar_isspace(gtk_text_iter_get_char(&start))) gtk_text_iter_forward_char(&start);
    end=start;
    if(!gtk_text_iter_ends_line(&end)) gtk_text_iter_forward_to_line_end(&end);
    if(gtk_text_iter_equal(&start,&end)) gtk_text_iter_set_line_offset(&start,0);
    if(gtk_text_iter_equal(&start,&end)) gtk_text_iter_forward_char(&end);
    gtk_text_buffer_apply_tag(code_text,tag,&start,&end);
}

// A page just shown has no size yet, and the height of its text is only known
// some frames later: the line is put back in the middle until it stays there.
static gboolean code_center(GtkWidget *w,GdkFrameClock *clock,gpointer data) {
    (void)clock; (void)data;
    int turns=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w),"center"))-1;
    GtkTextView *view=GTK_TEXT_VIEW(w);
    GtkAdjustment *scroll=gtk_scrollable_get_vadjustment(GTK_SCROLLABLE(w));
    double page=gtk_adjustment_get_page_size(scroll);
    if(gtk_widget_get_height(w)>60 && page>60) {
        GtkTextIter at,end;
        GdkRectangle line,last;
        gtk_text_buffer_get_iter_at_mark(gtk_text_view_get_buffer(view),&at,gtk_text_buffer_get_insert(gtk_text_view_get_buffer(view)));
        gtk_text_buffer_get_end_iter(gtk_text_view_get_buffer(view),&end);
        gtk_text_view_get_iter_location(view,&at,&line);
        gtk_text_view_get_iter_location(view,&end,&last);
        // A line that GTK has not measured yet counts for nothing.
        int lines=gtk_text_iter_get_line(&end);
        bool ready=line.height>0 && last.y>=lines*line.height*0.9 && gtk_adjustment_get_upper(scroll)>=last.y+last.height;
        double top=line.y+line.height/2.0-page/2;
        top=CLAMP(top,0,MAX(0,gtk_adjustment_get_upper(scroll)-page));
        if(ready && fabs(gtk_adjustment_get_value(scroll)-top)<2) turns=MIN(turns,3);
        else gtk_adjustment_set_value(scroll,top);
    }
    g_object_set_data(G_OBJECT(w),"center",GINT_TO_POINTER(turns));
    return turns>0 ? G_SOURCE_CONTINUE : G_SOURCE_REMOVE;
}

void bs_code_line(int32_t line) {
    if(!code_shown || line<1) return;
    GtkTextIter at;
    gtk_text_buffer_get_iter_at_line(code_text,&at,MIN(line,gtk_text_buffer_get_line_count(code_text))-1);
    gtk_text_buffer_place_cursor(code_text,&at);
    gtk_window_present(win);
    gtk_widget_grab_focus(code_view);
    if(GPOINTER_TO_INT(g_object_get_data(G_OBJECT(code_view),"center"))<1) gtk_widget_add_tick_callback(code_view,code_center,NULL,NULL);
    g_object_set_data(G_OBJECT(code_view),"center",GINT_TO_POINTER(600));
}

void bs_code_error(int32_t line,const uint8_t *text,size_t n) {
    if(!code_shown || !code_note) return;
    g_autofree char *reason=copy_text(text,n);
    code_mark(line,reason);
    if(*reason) bs_code_line(line);
}

static void turn_clicked(GtkButton *button,gpointer data) {
    (void)button; (void)data;
    request(!strcmp(gtk_label_get_text(GTK_LABEL(code_chip)),"Blood") ? SCRIPT_TO_LUAU : SCRIPT_TO_BLOOD);
}

void bs_code_kind(bool blood) {
    if(!code_page) return;
    if(!code_chip) {
        GtkWidget *bar=gtk_widget_get_first_child(code_page);
        code_chip=style(gtk_label_new(""),"chip");
        gtk_box_insert_child_after(GTK_BOX(bar),code_chip,gtk_widget_get_first_child(bar));
        code_turn=gtk_button_new_with_label("");
        g_signal_connect(code_turn,"clicked",G_CALLBACK(turn_clicked),NULL);
        gtk_box_insert_child_after(GTK_BOX(bar),code_turn,code_chip);
        code_note=label("","code-error");
        gtk_label_set_wrap(GTK_LABEL(code_note),TRUE);
        gtk_label_set_wrap_mode(GTK_LABEL(code_note),PANGO_WRAP_WORD_CHAR);
        gtk_label_set_selectable(GTK_LABEL(code_note),TRUE);
        gtk_box_insert_child_after(GTK_BOX(code_page),code_note,bar);
        gtk_text_buffer_create_tag(code_text,"script-error","underline",PANGO_UNDERLINE_ERROR,
                                   "paragraph-background","#4a2329",NULL);
        g_autoptr(GtkCssProvider) css=gtk_css_provider_new();
        static const char look[]=".shell .code-error {padding:6px 10px; background:#4a2329; color:#ffd7da;}";
#if GTK_CHECK_VERSION(4,12,0)
        gtk_css_provider_load_from_string(css,look);
#else
        gtk_css_provider_load_from_data(css,look,-1);
#endif
        gtk_style_context_add_provider_for_display(gdk_display_get_default(),GTK_STYLE_PROVIDER(css),
                                                   GTK_STYLE_PROVIDER_PRIORITY_APPLICATION+1);
    }
    gtk_label_set_text(GTK_LABEL(code_chip),blood ? "Blood" : "Luau");
    gtk_button_set_label(GTK_BUTTON(code_turn),blood ? "Convertir en Luau" : "Convertir en Blood");
    gtk_widget_set_tooltip_text(code_turn,blood ? "Écrire ce script en Luau (Ctrl+Maj+L)" : "Écrire ce script en Blood (Ctrl+Maj+B)");
    GtkSourceLanguage *language=blood ? blood_source() :
        gtk_source_language_manager_get_language(gtk_source_language_manager_get_default(),"lua");
    gtk_source_buffer_set_language(GTK_SOURCE_BUFFER(code_text),language);
    gtk_source_view_set_insert_spaces_instead_of_tabs(GTK_SOURCE_VIEW(code_view),blood);
    code_mark(0,"");
}

// Only used by tests/studio_roblox_editor.sh, with BLOODSTUDIO_TEST_SCRIPTS:
// an invented game goes from Luau to Blood and back in the window.
extern void *bs_binary_current(void);
extern bool bs_edit_test_pick(void *v,const char *name);
extern bool bs_edit_test_idle(void *v);
extern void bs_edit_test_type(void *v,int field,const char *text);
extern const char *bs_edit_test_class(void *v);
extern GtkWindow *bs_list_test(const char *query,int *count);
extern void bs_list_test_choose(int row);
static void require_test(bool ok,const char *check);
static bool capture_window(GtkWindow *w,const char *file);
static bool said(const char *text);
static bool in_output(const char *text); // the same, and the panel keeps its lines
static void say_step(const char *text);
static bool project_key(guint key,GdkModifierType state);
static int test_step;
static char *test_dir;

static bool code_has(const char *text) {
    GtkTextIter a,b;
    gtk_text_buffer_get_bounds(code_text,&a,&b);
    g_autofree char *all=gtk_text_buffer_get_text(code_text,&a,&b,TRUE);
    return strstr(all,text)!=NULL;
}
static bool chip_says(const char *text) { return code_shown && code_chip && !strcmp(gtk_label_get_text(GTK_LABEL(code_chip)),text); }
static int cursor_line(void) {
    GtkTextIter at;
    gtk_text_buffer_get_iter_at_mark(code_text,&at,gtk_text_buffer_get_insert(code_text));
    return gtk_text_iter_get_line(&at)+1;
}
static bool colored(const char *word) {
    GtkTextIter at,start,end;
    gtk_text_buffer_get_start_iter(code_text,&at);
    if(!gtk_text_iter_forward_search(&at,word,0,&start,&end,NULL)) return false;
    gtk_source_buffer_ensure_highlight(GTK_SOURCE_BUFFER(code_text),&start,&end);
    g_autoptr(GSList) tags=gtk_text_iter_get_tags(&start);
    return tags!=NULL;
}
static void add_line(int line,const char *text) {
    GtkTextIter at;
    gtk_text_buffer_get_iter_at_line(code_text,&at,line-1);
    gtk_text_buffer_insert(code_text,&at,text,-1);
}
static void drop_line(int line) {
    GtkTextIter a,b;
    gtk_text_buffer_get_iter_at_line(code_text,&a,line-1);
    gtk_text_buffer_get_iter_at_line(code_text,&b,line);
    gtk_text_buffer_delete(code_text,&a,&b);
}
static bool press_script(guint key) { return script_key(NULL,key,0,GDK_CONTROL_MASK|GDK_SHIFT_MASK,NULL); }

static gboolean scripts_step(gpointer data) {
    (void)data;
    static int wait,shot;
    int count=0, before=test_step;
    void *v=bs_binary_current();
    GtkWindow *list=NULL;
    if(++wait>=160) g_printerr("last message: %s\n",gtk_label_get_text(GTK_LABEL(message)));
    require_test(wait<160,"script test timeout");
    switch(test_step) {
    case 0:
        if(!v || !project_view || !said("Jeu Roblox ouvert")) break;
        require_test(gtk_widget_is_sensitive(ribbon_view) && gtk_widget_is_sensitive(tabs[4]),"Script tab usable");
        require_test(!strcmp(gtk_stack_get_visible_child_name(GTK_STACK(ribbons)),"Script"),"Script tab shown");
        test_step=30;
        break;
    case 30: {
        GtkWidget *menu=gtk_widget_get_ancestor(gtk_widget_get_ancestor(script_summary,GTK_TYPE_POPOVER),GTK_TYPE_MENU_BUTTON);
        if(!shot++) gtk_menu_button_popup(GTK_MENU_BUTTON(menu));
        g_autofree char *path=g_build_filename(test_dir,"scripts-menu.png",NULL);
        if(shot<6 || !bs_snapshot_menu(menu,path)) break;
        require_test(!strcmp(gtk_label_get_text(GTK_LABEL(script_summary)),"Scripts du jeu  ·  0 en Blood, 6 en Luau"),"scripts counted");
        gtk_menu_button_popdown(GTK_MENU_BUTTON(menu));
        shot=0;
        test_step=1;
        break;
    }
    case 1: // Once only: each choice asks for a new layout, and no picture comes.
        if(!shot++) require_test(bs_edit_test_pick(v,"Prices"),"module in Explorer");
        if(strcmp(bs_edit_test_class(v),"ModuleScript · Luau")) break;
        if(!capture_window(win,"scripts-luau.png")) break;
        for(GSList *l=script_buttons;l;l=l->next) require_test(gtk_widget_is_sensitive(l->data),"script commands ready");
        request(SCRIPT_COMMAND);
        post(125,0,0,0); // Refused while studio rewrites the scripts.
        test_step=2;
        break;
    case 2:
        // The conversion may already be told too: keep that line for the next step.
        if(!in_output("Attendez la fin de la conversion.")) break;
        test_step=3;
        break;
    case 3:
        list=bs_list_test(NULL,&count);
        if(!list || !count) break;
        require_test(count==1,"one script stays in Luau");
        require_test(said("5 scripts convertis en Blood. 1 script reste en Luau"),"conversion told");
        if(!capture_window(list,"scripts-kept.png")) break;
        bs_list_test_choose(0);
        test_step=4;
        break;
    case 4:
        if(!chip_says("Luau") || cursor_line()!=2) break;
        require_test(code_has("local = 1"),"refused script opened");
        gtk_window_close(bs_list_test(NULL,&count));
        require_test(project_key(GDK_KEY_Escape,0),"Escape leaves the code");
        test_step=5;
        break;
    case 5:
        require_test(bs_edit_test_pick(v,"Prices"),"module in Explorer");
        if(strcmp(bs_edit_test_class(v),"ModuleScript · Blood")) break;
        post(127,0,0,0);
        test_step=6;
        break;
    case 6:
        if(!chip_says("Blood")) break;
        require_test(code_has("//! luau") && code_has("namespace prices"),"Blood text");
        require_test(colored("namespace") && colored("fn ") && !colored("Prices"),"Blood colors");
        if(!capture_window(win,"scripts-blood.png")) break;
        add_line(8,"    let = 12\n");
        require_test(project_key(GDK_KEY_s,GDK_CONTROL_MASK),"Ctrl+S");
        test_step=7;
        break;
    case 7: {
        if(!said("Modification refusée, rien n’est changé.") || !shown(code_note)) break;
        require_test(g_str_has_prefix(gtk_label_get_text(GTK_LABEL(code_note)),"Ligne 8 : "),"line in the note");
        GtkTextIter at;
        gtk_text_buffer_get_iter_at_line_offset(code_text,&at,7,6);
        GtkTextTag *tag=gtk_text_tag_table_lookup(gtk_text_buffer_get_tag_table(code_text),"script-error");
        require_test(gtk_text_iter_has_tag(&at,tag) && cursor_line()==8,"line underlined");
        require_test(code_has("let = 12") && gtk_text_buffer_get_modified(code_text),"typed text kept");
        shot=0;
        test_step=8;
        break;
    }
    case 8:
        if(++shot<4 || !capture_window(win,"scripts-error.png")) break;
        drop_line(8);
        add_line(8,"    print(\"été $$ ${1 + 1}\")\n");
        project_key(GDK_KEY_s,GDK_CONTROL_MASK);
        test_step=9;
        break;
    case 9:
        if(!said("Modification enregistrée dans src/ReplicatedStorage/Prices.blood") || shown(code_note)) break;
        require_test(!gtk_text_buffer_get_modified(code_text) && chip_says("Blood"),"saved in Blood");
        require_test(press_script(GDK_KEY_F),"Ctrl+Shift+F");
        test_step=10;
        break;
    case 10:
        if(!bs_list_test("PLAYERADDED",&count)) break;
        test_step=11;
        break;
    case 11:
        list=bs_list_test(NULL,&count);
        if(!list || count!=2) break;
        if(!capture_window(list,"scripts-search.png")) break;
        bs_list_test_choose(1);
        test_step=12;
        break;
    case 12:
        if(!code_has("onJoin") || !chip_says("Blood")) break;
        require_test(cursor_line()==11,"line of the result");
        gtk_window_close(bs_list_test(NULL,&count));
        require_test(press_script(GDK_KEY_L),"Ctrl+Shift+L");
        test_step=13;
        break;
    case 13:
        if(!said("Ce script est maintenant en Luau : src/ServerScriptService/Main.server.luau")) break;
        require_test(chip_says("Luau") && code_has("\r\n"),"first Luau text back");
        say_step("one in Luau");
        test_step=14;
        break;
    case 14:
        require_test(press_script(GDK_KEY_B),"Ctrl+Shift+B");
        test_step=15;
        break;
    case 15:
        if(!said("Ce script est maintenant en Blood : src/ServerScriptService/Main.server.blood") || !chip_says("Blood")) break;
        project_key(GDK_KEY_Escape,0);
        require_test(bs_edit_test_pick(v,"Prices"),"module again");
        bs_edit_test_type(v,0,"Tarifs"); // The renamed script keeps its file.
        post(123,0,0,0);
        test_step=16;
        break;
    case 16:
        if(!said("Modification enregistrée dans changes/") || !bs_edit_test_idle(v)) break;
        require_test(bs_edit_test_pick(v,"Tarifs"),"renamed");
        post(127,0,0,0);
        test_step=17;
        break;
    case 17:
        if(!chip_says("Blood") || !code_has("namespace prices")) break;
        project_key(GDK_KEY_Escape,0);
        require_test(bs_edit_test_pick(v,"Hello"),"second twin");
        post(124,0,0,0);
        test_step=18;
        break;
    case 18:
        if(!said("Modification enregistrée dans src/Workspace/Hello[2].server.blood") || !bs_edit_test_idle(v)) break;
        post(125,0,0,0);
        test_step=19;
        break;
    case 19:
        if(!said("Modification annulée.") || !bs_edit_test_idle(v)) break;
        request(SCRIPT_COMMAND+1);
        test_step=20;
        break;
    case 20:
        if(!said("5 scripts convertis en Luau. Le jeu ne change pas.")) break;
        test_step=21;
        break;
    case 21:
        require_test(bs_edit_test_pick(v,"Tarifs"),"renamed module");
        if(strcmp(bs_edit_test_class(v),"ModuleScript · Luau") || bs_building()) break;
        bs_close_binary();
        test_step=22;
        break;
    case 22:
        if(project_view || binary_dock || !gtk_widget_is_sensitive(buttons[9])) break;
        for(GSList *l=script_buttons;l;l=l->next)
            require_test(!gtk_widget_is_sensitive(l->data) && strstr(gtk_widget_get_tooltip_text(l->data),"Ouvrez d’abord"),"reason shown");
        say_step("Scripts OK");
        post(91,0,0,0);
        return G_SOURCE_REMOVE;
    }
    if(test_step!=before) wait=0;
    return G_SOURCE_CONTINUE;
}

void bs_scripts_test(const uint8_t *folder,size_t len) {
    if(!g_getenv("BLOODSTUDIO_TEST_SCRIPTS")) { bs_project_test(folder,len); return; }
    gtk_window_set_default_size(win,1280,800);
    test_dir=copy_text(folder,len);
    g_timeout_add(50,scripts_step,NULL);
}
