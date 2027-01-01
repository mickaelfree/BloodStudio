// SPDX-License-Identifier: GPL-3.0-only
// The Blood decoder supplies ordered instances and already projected faces.
// The inspector never owns an editable scene and has no path to Luau.
#include <gtk/gtk.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "binary_paint.h"
#include "attachment_axes.h"
#include "binary_tree.h"
#include "binary_motion.h"
#include "camera_input.h"
#include "project_ui.h"

extern GtkWindow *bs_owner(void);
extern GtkWidget *bs_mount_binary(GtkWidget *bar, GtkWidget *dock);
extern void bs_unmount_binary(void);
extern GtkWidget *bs_binary_dock(void);
extern bool bs_save_copy(const uint8_t*,size_t,const uint8_t*,size_t);
extern void bs_publish_place(GtkWindow *win,const uint8_t *bytes,size_t len,const char *filename);

enum { PAGE_ROWS = 100, MAX_INDENT = 12 };
typedef struct {
    char *name, *class_name, *search, *source;
    guint depth, index, available;
    int32_t id, parent, anchored, collide, rgb, locked;
    // Models and link owners are disjoint. Only link rows allocate a pair.
    bool has_transparency, model, link, in_world;
    union {
        struct { int32_t primary_id, primary_row; };
        struct { int32_t id, row; bool present; } *ends;
    };
    double transparency;
    double vectors[5][3];
    // Allocate world frames and optional pose or pivot columns only on demand.
    double (*extra)[3];
} BinaryRow;

typedef struct {
    GtkWidget *dock, *name, *close;
    GtkEventController *click, *drag, *wheel, *orbit;
    BsBinaryStyle *styles;
    BinaryRow *anchor;
    GtkWidget *search, *scroll, *counts, *previous, *next, *header;
    GtkWidget *canvas, *details, *source, *source_scroll, *parent, *primary, *hint;
    GtkWidget *connections, *end_button[2], *frame_ends;
    unsigned link_valid;
    float link_xy[4];
    GtkWidget *buttons[PAGE_ROWS];
    GPtrArray *rows, *filtered;
    GArray *faces;
    GtkWidget *toggle, *focus;
    BsBinaryMotion motion;
    bool *mask;
    guint *points, point_count;
    bool marker_dirty;
    unsigned marker_valid;
    float marker_xy[8];
    unsigned test_step;
    gboolean showing_all;
    BsTreeNode *tree;
    GBytes *snapshot;
    char *filename;
    guint start;
    BinaryRow *selected;
    gboolean limit;
    GtkWidget *mode, *details_scroll;
    struct BsEdit *edit; // Only for an open project.
} BinaryView;

static void free_row(gpointer data) {
    BinaryRow *row = data;
    g_free(row->name);
    g_free(row->class_name);
    g_free(row->search);
    g_free(row->source);
    if (row->link) g_free(row->ends);
    g_free(row->extra);
    g_free(row);
}

static void free_view(gpointer data) {
    BinaryView *view = data;
    g_clear_pointer(&view->snapshot, g_bytes_unref);
    g_free(view->filename);
    g_ptr_array_unref(view->filtered);
    g_ptr_array_unref(view->rows);
    g_array_unref(view->faces);
    g_free(view->mask);
    g_free(view->points);
    g_free(view->tree);
    g_free(view->styles);
    g_free(view->edit);
    g_free(view);
}

static GtkWidget *cell(const char *text, const char *style) {
    GtkWidget *label = gtk_label_new(text);
    gtk_widget_add_css_class(label, style);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_label_set_single_line_mode(GTK_LABEL(label), TRUE);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    return label;
}

static GtkWidget *append(GtkWidget *box, GtkWidget *widget) {
    gtk_box_append(GTK_BOX(box), widget);
    return widget;
}

static GtkWidget *line(GtkWidget *box, const char *style) {
    GtkWidget *row = append(box, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8));
    gtk_widget_add_css_class(row, style);
    return row;
}

static GtkWidget *expand(GtkWidget *w) {
    gtk_widget_set_hexpand(w, TRUE);
    return w;
}

static BsBinaryFit current_fit(BinaryView *v) {
    return bs_binary_fit(gtk_widget_get_width(v->canvas),gtk_widget_get_height(v->canvas));
}

static void draw(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer data) {
    (void)area;
    BinaryView *v = data;
    BsBinaryFit fit = bs_binary_fit(w,h);
    bs_binary_paint(cr,fit,(const BsBinaryFace *)v->faces->data,v->faces->len,
                    v->styles,v->rows->len);
    bs_attachment_link(cr,fit,v->link_xy,v->link_valid,
                       v->selected && !strcmp(v->selected->class_name,"AnimationConstraint"));
    bs_attachment_axes(cr,fit,v->marker_xy,v->marker_valid);
}

static const char camera_hint[] =
    "F to focus   ·   Right drag to look   ·   Shift + wheel for fine zoom   ·   Middle drag to pan   ·   Bounds only";
static bool edit_playing; // the line above the view shows the keys of the play
static const char edit_hint[] = "F : cadrer   ·   Clic droit : tourner   ·   Molette : avancer   ·   Clic du milieu : déplacer";

BinaryView *bs_binary_current(void) {
    GtkWidget *dock=bs_binary_dock();
    return dock ? g_object_get_data(G_OBJECT(dock),"binary-view") : NULL;
}

bool bs_binary_pending(void) {
    BinaryView *v=bs_binary_current();
    return v && (v->marker_dirty || bs_motion_pending(&v->motion));
}

int32_t bs_binary_poll(BinaryView *v,float *x,float *y,float *px,float *py) {
    if (!v || v!=bs_binary_current()) return 0;
    int cmd=bs_motion_poll_at(&v->motion,x,y,px,py);
    // Coalesce marker-only changes. Camera commands also refresh the marker.
    if (!cmd && v->marker_dirty) { v->marker_dirty=false; return 109; }
    return cmd;
}

bool bs_binary_in_focus(BinaryView *v,uint64_t i) {
    return i<v->rows->len && v->mask && v->mask[i];
}

void bs_binary_begin_frame(BinaryView *v) {
    g_array_set_size(v->faces,0);
}

void bs_binary_finish_frame(BinaryView *v,int32_t cmd,bool changed) {
    if (!changed) {
        if (cmd==BS_FOCUS)
            gtk_label_set_text(GTK_LABEL(v->hint),"No supported parts or resolved attachments in this selection.");
        return;
    }
    if (cmd==BS_FULL || cmd==BS_CONTENT) {
        v->showing_all=cmd==BS_FULL;
        if (v->toggle)
            gtk_button_set_label(GTK_BUTTON(v->toggle),v->showing_all ? "Fit content" : "Fit all");
    }
    if (!v->edit || !edit_playing) gtk_label_set_text(GTK_LABEL(v->hint),v->edit ? edit_hint : camera_hint);
    gtk_widget_queue_draw(v->canvas);
}

// Blood resolves a file referent to an unfiltered Explorer index. Recheck
// the class and ID after the final row has arrived, including forward links.
static BinaryRow *endpoint_target(BinaryView *v, BinaryRow *owner, unsigned slot) {
    if (!owner || !owner->link || slot>=2 || !owner->ends[slot].present) return NULL;
    int32_t id=owner->ends[slot].id, index=owner->ends[slot].row;
    if (id==-1 || index<0 || (guint)index>=v->rows->len) return NULL;
    BinaryRow *row=g_ptr_array_index(v->rows,(guint)index);
    if (row==owner || row->id!=id || row->index!=(guint)index) return NULL;
    return !strcmp(row->class_name,"Attachment") || !strcmp(row->class_name,"Bone") ? row : NULL;
}

int32_t bs_binary_link_row(BinaryView *v,int32_t slot) {
    BinaryRow *r=v->selected;
    if (v->limit || !r || !r->in_world) return -1;
    BinaryRow *point=endpoint_target(v,r,(unsigned)slot);
    return point && (point->available & (1u<<5)) ? (int32_t)point->index : -1;
}

// Independent of F, which still frames only selected attachments and parts.
static void frame_endpoints(GtkButton *button,gpointer data) {
    (void)button;
    BinaryView *v=data;
    int32_t a=bs_binary_link_row(v,0), b=bs_binary_link_row(v,1);
    if (a<0 && b<0) return;
    if (!v->mask) v->mask=g_new(bool,v->rows->len);
    memset(v->mask,0,sizeof *v->mask*v->rows->len);
    if (!v->points) v->points=g_new(guint,v->rows->len);
    v->point_count=0;
    if (a>=0) v->points[v->point_count++]=(guint)a;
    if (b>=0 && a!=b) v->points[v->point_count++]=(guint)b;
    bs_motion_request(&v->motion,BS_FOCUS);
}

static void request_focus(GtkButton *button,gpointer data) {
    (void)button;
    BinaryView *v=data;
    if (!v->selected || v->limit) return;
    if (!v->mask) v->mask=g_new(bool,v->rows->len);
    for (guint i=0;i<v->rows->len;++i) v->mask[i]=v->styles[i].selected;
    // F snapshots explicit attachment selections separately from the
    // expanded part mask, even if a different row is clicked before polling.
    v->point_count=0;
    for (guint i=0;i<v->rows->len;++i) {
        if (!v->mask[i]) continue;
        BinaryRow *row=g_ptr_array_index(v->rows,i);
        if (!(row->available & (1u<<5))) continue;
        if (!v->points) v->points=g_new(guint,v->rows->len);
        v->points[v->point_count++]=i;
    }
    bs_binary_focus_mask(v->tree,v->rows->len,v->mask);
    bs_motion_request(&v->motion,BS_FOCUS);
}

bool bs_binary_focus_key(GtkWidget *dock) {
    BinaryView *v=g_object_get_data(G_OBJECT(dock),"binary-view");
    if (!v || !v->selected || v->limit) return false;
    GtkWidget *active=gtk_window_get_focus(bs_owner());
    // In particular, never intercept a letter in the Explorer filter.
    if (!active || !(active==v->canvas || active==v->focus ||
                     gtk_widget_is_ancestor(active,v->scroll))) return false;
    request_focus(NULL,v);
    return true;
}

static void request_reset(GtkButton *button,gpointer data) {
    (void)button;
    BinaryView *v=data;
    if (!v->limit) bs_motion_request(&v->motion,v->toggle && !v->showing_all ? BS_CONTENT : BS_FULL);
}

static void orbit_begin(GtkGestureDrag *g,double x,double y,gpointer data) {
    (void)g; (void)x; (void)y;
    BinaryView *v=data;
    gtk_widget_grab_focus(v->canvas);
    bs_motion_begin(&v->motion);
}

static void orbit_update(GtkGestureDrag *g,double x,double y,gpointer data) {
    (void)g;
    BinaryView *v=data;
    if (!v->limit) bs_motion_offset(&v->motion,x,y);
}

static gboolean zoom(GtkEventControllerScroll *controller, double dx, double dy, gpointer data) {
    (void)dx;
    BinaryView *v=data;
    BsBinaryFit f=current_fit(v);
    if (!v->limit && f.scale>0) {
        BsWheel w=bs_wheel_input(controller,dy,640,480,f.x,f.y,f.scale);
        bs_motion_wheel_at(&v->motion,w.notches,w.fine,w.x,w.y);
    }
    return TRUE;
}

static void drag_begin(GtkGestureDrag *g,double x,double y,gpointer data) {
    (void)g; (void)x; (void)y;
    BinaryView *v=data;
    gtk_widget_grab_focus(v->canvas);
    bs_pan_begin(&v->motion);
}

static void drag_update(GtkGestureDrag *g,double dx,double dy,gpointer data) {
    (void)g;
    BinaryView *v=data;
    if (!v->limit) bs_pan_offset(&v->motion,dx,dy);
}

bool bs_binary_camera_key(GtkWidget *dock,guint key) {
    BinaryView *v=g_object_get_data(G_OBJECT(dock),"binary-view");
    if (!v || v->limit || gtk_window_get_focus(bs_owner())!=v->canvas) return false;
    if (key==GDK_KEY_0) request_reset(NULL,v);
    else if (key==GDK_KEY_equal || key==GDK_KEY_plus || key==GDK_KEY_minus)
        bs_motion_wheel(&v->motion,key==GDK_KEY_minus ? -1 : 1,false);
    else return false;
    return true;
}

static const char *flag(int32_t value) {
    return value == 1 ? "true" : value == 0 ? "false" : "—";
}

static void highlight(BinaryView *v) {
    for (guint i=0; i<PAGE_ROWS && v->buttons[i]; i++) {
        GtkWidget *w = v->buttons[i];
        BinaryRow *r = g_object_get_data(G_OBJECT(w),"instance");
        if (v->styles[r->index].selected)
            gtk_widget_add_css_class(w,"selected");
        else gtk_widget_remove_css_class(w,"selected");
    }
}

#include "binary_edit.h"

// Referents and Explorer indices are different domains. Check both against
// the complete preorder, never against a page or the filtered list.
static BinaryRow *primary_target(BinaryView *v, BinaryRow *r) {
    if (!r || !r->model || r->primary_id==-1 || r->primary_row<0 ||
        (guint)r->primary_row>=v->rows->len) return NULL;
    BinaryRow *part=g_ptr_array_index(v->rows,(guint)r->primary_row);
    return part!=r && part->id==r->primary_id ? part : NULL;
}

static void select_range(BinaryView *v, BinaryRow *r, gboolean extend) {
    guint target, anchor;
    size_t from = extend && v->anchor && g_ptr_array_find(v->filtered,v->anchor,&anchor) ? anchor : SIZE_MAX;
    size_t to = r && g_ptr_array_find(v->filtered,r,&target) ? target : SIZE_MAX;
    BsBinaryRange range = bs_binary_range(v->filtered->len,from,to,extend);
    if (from==SIZE_MAX || to==SIZE_MAX) v->anchor=r;
    bool changed = !r || v->selected != r;
    v->selected = r;
    if (changed) {
        v->marker_valid=0;
        v->link_valid=0;
        v->marker_dirty=r && !v->limit && ((r->available & (1u<<5)) ||
                        bs_binary_link_row(v,0)>=0 || bs_binary_link_row(v,1)>=0);
    }
    for (guint i=0;i<v->rows->len;i++) v->styles[i].selected=0;
    for (guint i=0;i<v->filtered->len;i++) {
        if (!bs_binary_contains(range,i)) continue;
        BinaryRow *row=g_ptr_array_index(v->filtered,i);
        v->styles[row->index].selected=1;
    }
    if (r) v->styles[r->index].selected=1;
    highlight(v);
    gtk_widget_queue_draw(v->canvas);
    gtk_widget_set_visible(v->primary,primary_target(v,r)!=NULL);
    gtk_widget_set_visible(v->connections,r && r->link);
    for (unsigned i=0;i<2;i++)
        gtk_widget_set_sensitive(v->end_button[i],endpoint_target(v,r,i)!=NULL);
    gtk_widget_set_sensitive(v->frame_ends,bs_binary_link_row(v,0)>=0 || bs_binary_link_row(v,1)>=0);
    gtk_widget_set_sensitive(v->parent,r && r->parent!=-1);
    gtk_widget_set_sensitive(v->focus,r && !v->limit);
    // A list filter refreshes the same selection on every keystroke.
    // Avoid copying up to 1 MiB and losing the reader's text selection.
    if (changed) {
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(v->source));
        gtk_text_buffer_set_text(buffer,r && r->source ? r->source : "",-1);
        gtk_widget_set_visible(v->source_scroll,r && r->source);
        edit_fill(v);
    }
    if (!r) {
        gtk_label_set_text(GTK_LABEL(v->details),"Select an instance in Explorer or the preview.");
        return;
    }
    g_autoptr(GString) details = g_string_new(NULL);
    if (bs_binary_count(range)>1)
        g_string_append_printf(details,"%zu selected · focused instance\n",bs_binary_count(range));
    if (r->rgb>=0) g_string_append_printf(details,"Color  #%06X\n",(unsigned)r->rgb);
    g_string_append_printf(details,"%s   ·   %s\nReferent  %d     Parent  %d",r->name,r->class_name,r->id,r->parent);
    if (r->anchored!=-1 || r->collide!=-1)
        g_string_append_printf(details,"\nAnchored  %s     CanCollide  %s",flag(r->anchored),flag(r->collide));
    if (r->locked!=-1) g_string_append_printf(details,"\nLocked  %s",flag(r->locked));
    if (r->has_transparency) g_string_append_printf(details,"\nTransparency  %.9g",r->transparency);
    if (r->model) {
        BinaryRow *part=primary_target(v,r);
        if (part)
            g_string_append_printf(details,"\nPrimaryPart  %s  (#%d)",part->name,part->id);
        else if (r->primary_id!=-1)
            g_string_append_printf(details,"\nPrimaryPart  #%d (unsupported)",r->primary_id);
        if (!(r->available & (1u<<9))) g_string_append(details,"\nModel pivot unavailable");
    }
    if (r->link) {
        for (unsigned i=0;i<2;i++) {
            BinaryRow *point=endpoint_target(v,r,i);
            g_string_append_printf(details,"\nAttachment%u  ",i);
            if (!r->ends[i].present) g_string_append(details,"not stored");
            else if (r->ends[i].id==-1) g_string_append(details,"None");
            else if (!point) g_string_append_printf(details,"#%d (unresolved)",r->ends[i].id);
            else g_string_append_printf(details,"%s  (#%d)%s",point->name,point->id,
                point->available & (1u<<5) ? "" : " (no world frame)");
        }
    }
    bool attachment=!strcmp(r->class_name,"Attachment") || !strcmp(r->class_name,"Bone");
    if (attachment && !(r->available & (1u<<5)))
        g_string_append(details,"\nWorld frame unavailable");
    static const char *fields[] = {"Size","Position","Right","Up","Back",
        "WorldPos","WorldRight","WorldUp","WorldBack","Origin","Right","Up","Back"};
    for (guint i=0; i<G_N_ELEMENTS(fields); ++i) {
        if (!(r->available & (1u<<i))) continue;
        if (i==1 && attachment) g_string_append(details,"\nLocal CFrame");
        if (i==5) g_string_append(details,"\nWorld frame · XYZ");
        if (i==9) g_string_append(details,r->model ? "\nModel pivot · world" :
                                   attachment ? "\nBone.Transform" : "\nPivotOffset · local");
        const double *a = i<5 ? r->vectors[i] : r->extra[i-5];
        g_string_append_printf(details,"\n%-10s %.9g, %.9g, %.9g",fields[i],a[0],a[1],a[2]);
    }
    if (r->source) g_string_append_printf(details,"\nSource  ·  %zu bytes%s",strlen(r->source),v->edit ? "" : "  ·  Read only");
    gtk_label_set_text(GTK_LABEL(v->details),details->str);
}

static void select_row(BinaryView *v, BinaryRow *r) {
    select_range(v,r,FALSE);
}

static void remember_shift(GtkGestureClick *gesture,int n,double x,double y,gpointer data) {
    (void)n; (void)x; (void)y;
    GdkModifierType state=gtk_event_controller_get_current_event_state(GTK_EVENT_CONTROLLER(gesture));
    g_object_set_data(G_OBJECT(data),"range",GINT_TO_POINTER((state&GDK_SHIFT_MASK)!=0));
}

static void clicked(GtkButton *w, gpointer data) {
    gboolean extend=GPOINTER_TO_INT(g_object_steal_data(G_OBJECT(w),"range"));
    select_range(data,g_object_get_data(G_OBJECT(w),"instance"),extend);
}

static gboolean children(BinaryView *v, guint index) {
    return index+1<v->rows->len && v->tree[index+1].parent==index;
}

static void toggle(GtkButton *w, gpointer data);
static gboolean navigate(GtkEventControllerKey *keys,guint key,guint code,GdkModifierType state,gpointer data);

static void refresh_page(BinaryView *v) {
    guint n = v->filtered->len;
    guint end = MIN(v->start+PAGE_ROWS,n);
    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    memset(v->buttons,0,sizeof v->buttons);
    for (guint i=v->start;i<end;i++) {
        BinaryRow *r = g_ptr_array_index(v->filtered,i);
        GtkWidget *entry = line(list,"group");
        GtkWidget *arrow = append(entry,gtk_button_new_with_label(v->tree[r->index].closed ? "▸" : "▾"));
        gtk_widget_set_margin_start(arrow,12*MIN(r->depth,MAX_INDENT));
        gtk_widget_set_size_request(arrow,22,-1);
        gtk_widget_set_focusable(arrow,FALSE);
        if (!children(v,r->index)) {
            gtk_widget_set_opacity(arrow,0);
            gtk_widget_set_sensitive(arrow,FALSE);
        } else {
            gtk_widget_set_sensitive(arrow,!*gtk_editable_get_text(GTK_EDITABLE(v->search)));
            gtk_widget_set_tooltip_text(arrow,v->tree[r->index].closed ? "Expand" : "Collapse");
            g_object_set_data(G_OBJECT(arrow),"instance",r);
            g_signal_connect(arrow,"clicked",G_CALLBACK(toggle),v);
        }
        GtkWidget *button = v->buttons[i-v->start] = append(entry,expand(gtk_button_new()));
        GtkGesture *press=gtk_gesture_click_new();
        gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(press),GTK_PHASE_CAPTURE);
        g_signal_connect(press,"pressed",G_CALLBACK(remember_shift),button);
        gtk_widget_add_controller(button,GTK_EVENT_CONTROLLER(press));
        GtkEventController *keys = gtk_event_controller_key_new();
        g_signal_connect(keys,"key-pressed",G_CALLBACK(navigate),v);
        gtk_widget_add_controller(button,keys);
        GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,6);
        gtk_button_set_child(GTK_BUTTON(button),row);
        GtkWidget *name = append(row,expand(cell(*r->name ? r->name : "(unnamed)","title")));
        gtk_label_set_width_chars(GTK_LABEL(name),1);
        GtkWidget *kind = append(row,cell(r->class_name,"field"));
        gtk_widget_set_size_request(kind,104,-1);
        g_autofree char *tip = g_strdup_printf("%s · %s · #%d · Parent %d · Depth %u",
                                              r->name,r->class_name,r->id,r->parent,r->depth);
        gtk_widget_set_tooltip_text(button,tip);
        g_object_set_data(G_OBJECT(button),"instance",r);
        g_signal_connect(button,"clicked",G_CALLBACK(clicked),v);
    }
    if (!n) append(list,cell(v->rows->len ? "No results" : "Empty hierarchy","group"));
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(v->scroll), list);
    gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(v->scroll)),0);
    g_autofree char *counts = g_strdup_printf("%u – %u / %u    ·    %u total",n?v->start+1:0,end,n,v->rows->len);
    gtk_label_set_text(GTK_LABEL(v->counts),counts);
    gtk_widget_set_sensitive(v->previous,v->start!=0);
    gtk_widget_set_sensitive(v->next,end<n);
    highlight(v);
}

static void filter_rows(GtkEditable *entry, gpointer data) {
    BinaryView *view = data;
    g_autofree char *query = g_utf8_casefold(gtk_editable_get_text(entry), -1);
    g_strstrip(query);
    g_ptr_array_set_size(view->filtered, 0);
    for (size_t i=0; i<view->rows->len;
         i=*query ? i+1 : bs_binary_next(view->tree,view->rows->len,i)) {
        BinaryRow *row = g_ptr_array_index(view->rows,i);
        if (!*query || strstr(row->search,query)) g_ptr_array_add(view->filtered,row);
    }
    view->start = 0;
    refresh_page(view);
    if (view->selected) select_row(view,view->selected);
}

static void reveal_range(BinaryView *v, BinaryRow *r, gboolean extend) {
    // When the selected instance is hidden, synchronously reset the search.
    guint i;
    if (!g_ptr_array_find(v->filtered,r,&i)) {
        bs_binary_reveal(v->tree,r->index);
        if (*gtk_editable_get_text(GTK_EDITABLE(v->search)))
            gtk_editable_set_text(GTK_EDITABLE(v->search),"");
        else filter_rows(GTK_EDITABLE(v->search),v);
        if (!g_ptr_array_find(v->filtered,r,&i)) return;
    }
    guint page = i / PAGE_ROWS * PAGE_ROWS;
    if (v->start!=page) {
        v->start = page;
        refresh_page(v);
    }
    select_range(v,r,extend);
    gtk_widget_grab_focus(v->buttons[i-page]);
}

static void reveal(BinaryView *v, BinaryRow *r) {
    reveal_range(v,r,FALSE);
}

static void pick(GtkGestureClick *gesture, int count, double x, double y, gpointer data) {
    (void)gesture; (void)count;
    BinaryView *v = data;
    uint64_t hit = bs_binary_pick((const BsBinaryFace *)v->faces->data,v->faces->len,
                                  current_fit(v),x,y,v->styles,v->rows->len);
    if (hit<v->rows->len) reveal(v,g_ptr_array_index(v->rows,hit));
    else select_row(v,NULL);
    gtk_widget_grab_focus(v->canvas);
}

static void endpoint_clicked(GtkButton *button,gpointer data) {
    BinaryView *v=data;
    unsigned slot=GTK_WIDGET(button)==v->end_button[0] ? 0 : 1;
    BinaryRow *target=endpoint_target(v,v->selected,slot);
    if (target) reveal(v,target);
}

static void primary_clicked(GtkButton *button,gpointer data) {
    (void)button;
    BinaryView *v=data;
    BinaryRow *target=primary_target(v,v->selected);
    if (target) reveal(v,target);
}

static void parent_clicked(GtkButton *button,gpointer data) {
    (void)button;
    BinaryView *v = data;
    if (!v->selected || v->selected->parent==-1) return;
    size_t parent = v->tree[v->selected->index].parent;
    if (parent!=SIZE_MAX) reveal(v,g_ptr_array_index(v->rows,parent));
}

static void fold(BinaryView *v, BinaryRow *r) {
    BsTreeNode *node = &v->tree[r->index];
    node->closed = !node->closed;
    filter_rows(GTK_EDITABLE(v->search),v);
    reveal(v,r);
}

static void toggle(GtkButton *w, gpointer data) {
    fold(data,g_object_get_data(G_OBJECT(w),"instance"));
}

static gboolean navigate(GtkEventControllerKey *keys,guint key,guint code,GdkModifierType state,gpointer data) {
    (void)code;
    if (state & (GDK_CONTROL_MASK|GDK_ALT_MASK)) return FALSE;
    BinaryView *v = data;
    GtkWidget *w = gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(keys));
    BinaryRow *r = g_object_get_data(G_OBJECT(w),"instance");
    if ((state&GDK_SHIFT_MASK) && key==GDK_KEY_space) {
        select_range(v,r,TRUE);
        return TRUE;
    }
    if (key==GDK_KEY_Up || key==GDK_KEY_Down) {
        guint i;
        if (!g_ptr_array_find(v->filtered,r,&i)) return FALSE;
        size_t next = bs_binary_step(v->filtered->len,i,key==GDK_KEY_Down);
        if (next!=SIZE_MAX) reveal_range(v,g_ptr_array_index(v->filtered,next),(state&GDK_SHIFT_MASK)!=0);
        return TRUE;
    }
    if (*gtk_editable_get_text(GTK_EDITABLE(v->search))) return FALSE;
    gboolean kids = children(v,r->index);
    if (key==GDK_KEY_Left) {
        if (kids && !v->tree[r->index].closed) fold(v,r);
        else if (r->parent!=-1) { select_row(v,r); parent_clicked(NULL,v); }
        return TRUE;
    }
    if (key==GDK_KEY_Right && kids) {
        if (v->tree[r->index].closed) fold(v,r);
        else reveal(v,g_ptr_array_index(v->rows,r->index+1));
        return TRUE;
    }
    return FALSE;
}

static void change_page(GtkButton *button, gpointer data) {
    BinaryView *view = data;
    if (GTK_WIDGET(button) == view->previous && view->start >= PAGE_ROWS)
        view->start -= PAGE_ROWS;
    else if (GTK_WIDGET(button) == view->next && view->start + PAGE_ROWS < view->filtered->len)
        view->start += PAGE_ROWS;
    else
        return;
    refresh_page(view);
}

static void close_binary(GtkButton *button,gpointer data) {
    (void)button; (void)data;
    bs_close_binary();
}

void bs_binary_disconnect(GtkWidget *dock) {
    BinaryView *v=g_object_get_data(G_OBJECT(dock),"binary-view");
    gtk_widget_remove_controller(v->canvas,v->click);
    gtk_widget_remove_controller(v->canvas,v->drag);
    gtk_widget_remove_controller(v->canvas,v->wheel);
    gtk_widget_remove_controller(v->canvas,v->orbit);
}

BinaryView *bs_binary_open(void) {
    BinaryView *v = g_new0(BinaryView,1);
    v->rows = g_ptr_array_new_with_free_func(free_row);
    v->filtered = g_ptr_array_new();
    v->faces = g_array_new(FALSE,FALSE,sizeof(BsBinaryFace));
    v->dock=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    g_object_set_data_full(G_OBJECT(v->dock),"binary-view",v,free_view);
    gtk_widget_add_css_class(v->dock,"shell");
    gtk_widget_add_css_class(v->dock,"binary");
    GtkWidget *bar=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_widget_add_css_class(bar,"shell");
    gtk_widget_add_css_class(bar,"binary");
    v->header=line(bar,"header");
    v->name=append(v->header,expand(cell("Binary Explorer","title")));
    gtk_label_set_width_chars(GTK_LABEL(v->name),1);
    v->mode=append(v->header,cell("Read only","play"));
    GtkWidget *fit=append(v->header,gtk_button_new_with_label("Reset view"));
    g_signal_connect(fit,"clicked",G_CALLBACK(request_reset),v);
    v->close=append(v->header,gtk_button_new_with_label("Close binary"));
    g_signal_connect(v->close,"clicked",G_CALLBACK(close_binary),v);
    v->canvas=bs_mount_binary(bar,v->dock);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(v->canvas),draw,v,NULL);
    GtkGesture *click = gtk_gesture_click_new();
    g_signal_connect(click,"pressed",G_CALLBACK(pick),v);
    gtk_widget_add_controller(v->canvas,GTK_EVENT_CONTROLLER(click));
    GtkGesture *drag = gtk_gesture_drag_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(drag),GDK_BUTTON_MIDDLE);
    g_signal_connect(drag,"drag-begin",G_CALLBACK(drag_begin),v);
    g_signal_connect(drag,"drag-update",G_CALLBACK(drag_update),v);
    g_signal_connect(drag,"drag-end",G_CALLBACK(drag_update),v);
    gtk_widget_add_controller(v->canvas,GTK_EVENT_CONTROLLER(drag));
    GtkGesture *orbit = gtk_gesture_drag_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(orbit),GDK_BUTTON_SECONDARY);
    g_signal_connect(orbit,"drag-begin",G_CALLBACK(orbit_begin),v);
    g_signal_connect(orbit,"drag-update",G_CALLBACK(orbit_update),v);
    g_signal_connect(orbit,"drag-end",G_CALLBACK(orbit_update),v);
    v->orbit=GTK_EVENT_CONTROLLER(orbit);
    gtk_widget_add_controller(v->canvas,v->orbit);
    GtkEventController *wheel = gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
    g_signal_connect(wheel,"scroll",G_CALLBACK(zoom),v);
    gtk_widget_add_controller(v->canvas,wheel);
    v->click=GTK_EVENT_CONTROLLER(click);
    v->drag=GTK_EVENT_CONTROLLER(drag);
    v->wheel=wheel;
    v->hint = append(line(bar,"status"),expand(cell("","muted")));
    gtk_label_set_width_chars(GTK_LABEL(v->hint),1);

    GtkWidget *panel = append(v->dock,gtk_paned_new(GTK_ORIENTATION_VERTICAL));
    gtk_widget_set_vexpand(panel,TRUE);
    GtkWidget *tree = gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    GtkWidget *properties = gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_paned_set_start_child(GTK_PANED(panel),tree);
    gtk_paned_set_end_child(GTK_PANED(panel),properties);
    gtk_paned_set_position(GTK_PANED(panel),370);
    gtk_paned_set_shrink_start_child(GTK_PANED(panel),FALSE);
    gtk_paned_set_shrink_end_child(GTK_PANED(panel),FALSE);
    append(line(tree,"panel"),expand(cell("Explorer","title")));
    v->search = append(tree,gtk_search_entry_new());
    g_object_set(v->search,"placeholder-text","Name, class or referent",NULL);
    v->scroll = append(tree,gtk_scrolled_window_new());
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(v->scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(v->scroll,TRUE);
    gtk_widget_set_size_request(v->scroll,310,100);
    GtkWidget *footer = line(tree,"status");
    v->counts = append(footer,expand(cell("","muted")));
    v->previous = append(footer,gtk_button_new_with_label("Previous"));
    v->next = append(footer,gtk_button_new_with_label("Next"));
    g_signal_connect(v->search,"changed",G_CALLBACK(filter_rows),v);
    g_signal_connect(v->previous,"clicked",G_CALLBACK(change_page),v);
    g_signal_connect(v->next,"clicked",G_CALLBACK(change_page),v);

    GtkWidget *heading = line(properties,"panel");
    append(heading,expand(cell("Properties","title")));
    v->focus = append(heading,gtk_button_new_with_label("Focus"));
    gtk_widget_set_tooltip_text(v->focus,"Frame selected attachments, parts and descendant parts (F)");
    g_signal_connect(v->focus,"clicked",G_CALLBACK(request_focus),v);
    v->parent = append(heading,gtk_button_new_with_label("Go to parent"));
    g_signal_connect(v->parent,"clicked",G_CALLBACK(parent_clicked),v);
    v->primary = append(properties,gtk_button_new_with_label("Go to PrimaryPart"));
    gtk_widget_set_visible(v->primary,FALSE);
    g_signal_connect(v->primary,"clicked",G_CALLBACK(primary_clicked),v);
    v->connections = line(properties,"panel");
    gtk_widget_set_visible(v->connections,FALSE);
    for (unsigned i=0;i<2;i++) {
        v->end_button[i]=append(v->connections,gtk_button_new_with_label(i ? "A1" : "A0"));
        gtk_widget_set_tooltip_text(v->end_button[i],i ? "Go to Attachment1" : "Go to Attachment0");
        g_signal_connect(v->end_button[i],"clicked",G_CALLBACK(endpoint_clicked),v);
    }
    v->frame_ends=append(v->connections,expand(gtk_button_new_with_label("Frame ends")));
    gtk_widget_set_tooltip_text(v->frame_ends,"Frame resolved endpoints without changing selection");
    g_signal_connect(v->frame_ends,"clicked",G_CALLBACK(frame_endpoints),v);
    GtkWidget *details_scroll = v->details_scroll = append(properties,gtk_scrolled_window_new());
    gtk_widget_set_size_request(details_scroll,-1,96);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(details_scroll),TRUE);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(details_scroll),180);
    v->details = gtk_label_new("");
    gtk_widget_add_css_class(v->details,"details");
    gtk_label_set_selectable(GTK_LABEL(v->details),TRUE);
    gtk_label_set_xalign(GTK_LABEL(v->details),0);
    gtk_label_set_yalign(GTK_LABEL(v->details),0);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(details_scroll),v->details);

    v->source_scroll = append(properties,gtk_scrolled_window_new());
    gtk_widget_set_vexpand(v->source_scroll,TRUE);
    gtk_widget_set_size_request(v->source_scroll,-1,75);
    v->source = gtk_text_view_new();
    gtk_widget_add_css_class(v->source,"source");
    gtk_text_view_set_editable(GTK_TEXT_VIEW(v->source),FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(v->source),TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(v->source),10);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(v->source),6);
    gtk_text_buffer_set_enable_undo(gtk_text_view_get_buffer(GTK_TEXT_VIEW(v->source)),FALSE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(v->source_scroll),v->source);
    return v;
}

void bs_binary_row(BinaryView *view, uint64_t depth, const uint8_t *name, size_t length,
                   const uint8_t *class_name, size_t class_length, int32_t id, int32_t parent) {
    BinaryRow *row = g_new0(BinaryRow, 1);
    row->name = length ? g_strndup((const char *)name, length) : g_strdup("");
    row->class_name = g_strndup((const char *)class_name, class_length);
    row->depth = (guint)depth;
    row->id = id;
    row->index = view->rows->len;
    row->anchored = row->collide = row->locked = -1;
    row->parent = parent;
    g_autofree char *key = g_strdup_printf("%s\n%s\n%d", row->name, row->class_name, row->id);
    row->search = g_utf8_casefold(key, -1);
    g_ptr_array_add(view->rows, row);
}

// These setters are emitted immediately after their owning row.
static BinaryRow *last_row(BinaryView *v) {
    return g_ptr_array_index(v->rows,v->rows->len-1);
}

void bs_binary_model(BinaryView *v, int32_t primary, int32_t index) {
    BinaryRow *r=last_row(v);
    r->model=true;
    r->primary_id=primary;
    r->primary_row=index;
}

void bs_binary_flags(BinaryView *v, int32_t anchored, int32_t collide, int32_t rgb, int32_t locked) {
    BinaryRow *r = last_row(v);
    r->anchored = anchored;
    r->collide = collide;
    r->rgb = rgb;
    r->locked = locked;
}

void bs_binary_endpoint(BinaryView *v,int32_t slot,int32_t id,int32_t row,bool in_world) {
    BinaryRow *owner=last_row(v);
    if (slot<0 || slot>1 || owner->model) return;
    if (!owner->link) {
        owner->ends=g_malloc0_n(2,sizeof *owner->ends);
        owner->link=true;
        owner->in_world=in_world;
    }
    owner->ends[slot].id=id;
    owner->ends[slot].row=row;
    owner->ends[slot].present=true;
}

void bs_binary_transparency(BinaryView *v, double value) {
    BinaryRow *r = last_row(v);
    r->has_transparency = true;
    r->transparency = value;
}

void bs_binary_vector(BinaryView *v, int32_t field, double x, double y, double z) {
    BinaryRow *r = last_row(v);
    if (field<0 || field>=13) return;
    if (field>=5 && !r->extra) r->extra=g_malloc0_n(8,sizeof *r->extra);
    double *a=field<5 ? r->vectors[field] : r->extra[field-5];
    r->available |= 1u<<field;
    a[0]=x; a[1]=y; a[2]=z;
}

int32_t bs_binary_focus_point(BinaryView *v, uint64_t offset) {
    return offset<v->point_count ? (int32_t)v->points[offset] : -1;
}

int32_t bs_binary_marker_row(BinaryView *v) {
    v->marker_dirty=false;
    v->link_valid=0;
    v->marker_valid=0;
    if (v->limit || !v->selected || !(v->selected->available & (1u<<5))) return -1;
    gtk_widget_queue_draw(v->canvas);
    return (int32_t)v->selected->index;
}

void bs_binary_link_point(BinaryView *v,int32_t slot,float x,float y) {
    if (slot<0 || slot>1 || !isfinite(x) || !isfinite(y) || bs_binary_link_row(v,slot)<0) return;
    v->link_xy[2*slot]=x;
    v->link_xy[2*slot+1]=y;
    v->link_valid |= 1u<<slot;
    gtk_widget_queue_draw(v->canvas);
}

void bs_binary_marker_point(BinaryView *v, int32_t axis, float x, float y) {
    if (axis<0 || axis>3 || !isfinite(x) || !isfinite(y)) return;
    v->marker_xy[axis*2]=x;
    v->marker_xy[axis*2+1]=y;
    v->marker_valid |= 1u<<axis;
}

void bs_binary_source(BinaryView *v, const uint8_t *text, size_t length) {
    last_row(v)->source = length ? g_strndup((const char *)text,length) : g_strdup("");
}

void bs_binary_face(BinaryView *v, uint64_t index, float ax,float ay,float bx,float by,
                    float cx,float cy,float dx,float dy,float shade,
                    float za,float zb,float zc,float zd) {
    if (index>=v->rows->len || v->limit || !isfinite(shade)) return;
    BsBinaryFace face = {index,{ax,ay,bx,by,cx,cy,dx,dy},shade,{za,zb,zc,zd}};
    for (int i=0;i<4;i++) if (!(face.inv_z[i]>0) || !isfinite(face.inv_z[i])) return;
    for (int i=0;i<8;i++) if (!isfinite(face.xy[i])) return;
    g_array_append_val(v->faces,face);
}

static void switch_frame(GtkButton *button, gpointer data) {
    BinaryView *v = data;
    (void)button;
    bs_motion_request(&v->motion,v->showing_all ? BS_CONTENT : BS_FULL);
}

// Blood retains both starting poses and reprojects the same set of boxes.
void bs_binary_overview(BinaryView *v) {
    if (v->toggle || v->limit) return;
    v->toggle = append(gtk_widget_get_parent(v->hint),gtk_button_new_with_label("Fit all"));
    gtk_widget_set_tooltip_text(v->toggle,"Switch between the entire place and the objects above its foundation");
    g_signal_connect(v->toggle,"clicked",G_CALLBACK(switch_frame),v);
}

void bs_binary_limit(BinaryView *v) {
    v->limit = TRUE;
    g_array_set_size(v->faces,0);
}

static void review_snapshot(GtkButton *button, gpointer data) {
    (void)button;
    BinaryView *view = data;
    gsize length = 0;
    const uint8_t *bytes = g_bytes_get_data(view->snapshot, &length);
    bs_publish_place(bs_owner(), bytes, length, view->filename);
}

static void snapshot_path(GObject *dialog,GAsyncResult *res,gpointer user_data) {
    g_autoptr(GtkWidget) dock=GTK_WIDGET(user_data);
    g_autoptr(GError) error=NULL;
    g_autoptr(GFile) file=gtk_file_dialog_save_finish(GTK_FILE_DIALOG(dialog),res,&error);
    if (!gtk_widget_get_root(dock) || g_error_matches(error,GTK_DIALOG_ERROR,GTK_DIALOG_ERROR_DISMISSED)) return;
    BinaryView *v=g_object_get_data(G_OBJECT(dock),"binary-view");
    g_autofree char *path=file ? g_file_get_path(file) : NULL;
    const char *suffix=g_str_has_suffix(v->filename,".rbxl") ? ".rbxl" : ".rbxm";
    gsize length;
    const uint8_t *bytes=g_bytes_get_data(v->snapshot,&length);
    bool ok=path && g_str_has_suffix(path,suffix) && bs_save_copy((const uint8_t*)path,strlen(path),bytes,length);
    gtk_label_set_text(GTK_LABEL(v->hint),ok ? "Exact copy verified and saved. Original unchanged." :
        "Copy failed. Check storage and choose an unused local name with the original extension.");
}

static void copy_snapshot(GtkButton *button,gpointer data) {
    (void)button;
    BinaryView *v=data;
    g_autoptr(GtkFileDialog) dialog=gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog,"Save unchanged binary");
    gtk_file_dialog_set_initial_name(dialog,g_str_has_suffix(v->filename,".rbxl") ? "Copy.rbxl" : "Copy.rbxm");
    gtk_file_dialog_set_modal(dialog,TRUE);
    gtk_file_dialog_save(dialog,bs_owner(),NULL,snapshot_path,g_object_ref(v->dock));
}

void bs_binary_snapshot(BinaryView *view, const uint8_t *data, size_t length,
                        const uint8_t *name, size_t n, bool reviewable,
                        const uint8_t *summary, size_t summary_length) {
    if (!data || !length || !name || !n || view->snapshot) return;
    view->snapshot = g_bytes_new(data, length);
    view->filename = g_strndup((const char *)name, n);
    gtk_label_set_text(GTK_LABEL(view->name),view->filename);
    g_autofree char *inventory=g_strndup((const char *)summary,summary_length);
    gtk_widget_set_tooltip_text(view->name,inventory);
    if (g_str_has_suffix(view->filename,".rbxl") || g_str_has_suffix(view->filename,".rbxm")) {
        GtkWidget *copy=append(view->header,gtk_button_new_with_label("Save exact copy…"));
        gtk_widget_set_tooltip_text(copy,inventory);
        g_signal_connect(copy,"clicked",G_CALLBACK(copy_snapshot),view);
    }
    if (!reviewable) return;
    GtkWidget *review = gtk_button_new_with_label("Publish .rbxl…");
    gtk_widget_add_css_class(review, "apply");
    gtk_widget_set_tooltip_text(review, "Envoyer une copie intégrale de ce fichier binaire");
    gtk_box_append(GTK_BOX(view->header), review);
    g_signal_connect(review, "clicked", G_CALLBACK(review_snapshot), view);
}

void bs_binary_show(BinaryView *view) {
    view->tree = g_new0(BsTreeNode,view->rows->len);
    view->styles = g_new0(BsBinaryStyle,view->rows->len);
    for (guint i=0;i<view->rows->len;++i) {
        BinaryRow *r = g_ptr_array_index(view->rows,i);
        view->styles[i].rgb = r->rgb;
        view->styles[i].locked = r->locked==1;
        view->styles[i].transparency = r->transparency;
        view->tree[i].depth = r->depth;
        view->tree[i].parent = bs_binary_parent(view->tree,i,r->depth);
    }
    filter_rows(GTK_EDITABLE(view->search),view);
    select_row(view,NULL);
    gtk_label_set_text(GTK_LABEL(view->hint),view->limit ?
        "Preview unavailable above 4,096 boxes. All instances remain in Explorer." :
        view->faces->len ? camera_hint :
                           "No visible parts with supported size and transform.");

    gtk_widget_grab_focus(view->search);
}

// A new version of the same project replaces the view. Blood finds the same
// instances again by path, then restores what the person was looking at.
int32_t bs_binary_selected(BinaryView *v) {
    return v && v->selected ? (int32_t)v->selected->index : -1;
}

bool bs_binary_closed(BinaryView *v,uint64_t i) { return v && i<v->rows->len && v->tree[i].closed; }

void bs_binary_fold(BinaryView *v,uint64_t i) { if (i<v->rows->len) v->tree[i].closed=true; }

// A new list has no height yet: bring the selected row into view once it has.
static gboolean scroll_to_row(GtkWidget *w,GdkFrameClock *clock,gpointer data) {
    (void)clock;
    BinaryView *v=data;
    graphene_rect_t box;
    for (guint i=0;v->selected && i<PAGE_ROWS && v->buttons[i];i++) {
        if (g_object_get_data(G_OBJECT(v->buttons[i]),"instance")!=v->selected) continue;
        GtkWidget *list=gtk_widget_get_ancestor(gtk_widget_get_parent(v->buttons[i]),GTK_TYPE_VIEWPORT);
        GtkWidget *rows=list ? gtk_viewport_get_child(GTK_VIEWPORT(list)) : NULL;
        if (!rows || !gtk_widget_compute_bounds(v->buttons[i],rows,&box) || box.size.height<1) return G_SOURCE_CONTINUE;
        gtk_adjustment_clamp_page(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(w)),
                                  box.origin.y-30,box.origin.y+box.size.height+30);
        break;
    }
    return G_SOURCE_REMOVE;
}

void bs_binary_restore(BinaryView *v,int32_t row,const uint8_t *search,size_t n) {
    g_autofree char *query=n ? g_strndup((const char *)search,n) : g_strdup("");
    if (*query) gtk_editable_set_text(GTK_EDITABLE(v->search),query);
    else filter_rows(GTK_EDITABLE(v->search),v);
    if (row>=0 && (guint)row<v->rows->len) reveal(v,g_ptr_array_index(v->rows,(guint)row));
    gtk_widget_add_tick_callback(v->scroll,scroll_to_row,v,NULL);
    if (bs_code_shown()) bs_code_focus();
}

#include "binary_exercise.h"
