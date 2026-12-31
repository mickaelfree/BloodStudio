// SPDX-License-Identifier: GPL-3.0-only
// GTK widgets for the desktop commands declared in menus.blood and ribbon.blood.
#include "tabler.h"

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
static void filter_log(GtkEditable *q,gpointer data) {
    (void)data;
    const char *needle=gtk_editable_get_text(q);
    for(GtkWidget *w=gtk_widget_get_first_child(log_rows);w;w=gtk_widget_get_next_sibling(w))
        visible(w,!needle[0] || g_str_match_string(needle,gtk_label_get_text(GTK_LABEL(w)),TRUE));
}
static void write_log(const char *s) {
    if (*gtk_label_get_text(GTK_LABEL(message))) {
        GtkWidget *line=label(gtk_label_get_text(GTK_LABEL(message)),"log");
        gtk_label_set_selectable(GTK_LABEL(line),TRUE);
        gtk_label_set_wrap(GTK_LABEL(line),TRUE);
        gtk_label_set_wrap_mode(GTK_LABEL(line),PANGO_WRAP_WORD_CHAR);
        gtk_label_set_max_width_chars(GTK_LABEL(line),1);
        gtk_box_insert_child_after(GTK_BOX(log_rows),line,message);
        GtkWidget *excess=gtk_widget_get_next_sibling(line);
        for(int i=0;i<98 && excess;i++) excess=gtk_widget_get_next_sibling(excess);
        if(excess) gtk_box_remove(GTK_BOX(log_rows),excess);
    }
    gtk_label_set_text(GTK_LABEL(message),s);
    filter_log(GTK_EDITABLE(log_filter),NULL);
}
static void dock_state(void);
void bs_publish_status(const char *s) {
    visible(output,true);
    dock_state();
    gtk_editable_set_text(GTK_EDITABLE(log_filter),"");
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
    if(id>0) {
        if(!buttons[id]) buttons[id]=button;
        instances[id]=g_slist_prepend(instances[id],button);
        g_signal_connect(button,"clicked",G_CALLBACK(command_clicked),GINT_TO_POINTER(id));
        if(tip) gtk_widget_set_tooltip_text(button,tip);
    } else {
        gtk_widget_set_sensitive(button,FALSE);
        g_autofree char *reason=g_strdup_printf("%s · Unavailable in this build",tip?tip:"");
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
    if(!n) { append(menu_items,gtk_separator_new(GTK_ORIENTATION_HORIZONTAL)); return; }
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
    GtkWidget *button=command(id,child,styles[group],id==28?"Rotate 90° around Y  ·  Ctrl+R":id==31?"Drag horizontally by 60 px per 90° turn  ·  Ctrl+4":text);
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
    append(bar,command(0,label("All Messages  ▾","caption"),"chip","Message types"));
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
    append(output,scroll(log_rows,false));
    g_signal_connect(log_filter,"changed",G_CALLBACK(filter_log),NULL);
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
static void desktop(void) {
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
    append(status,hints); append(root,status);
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
