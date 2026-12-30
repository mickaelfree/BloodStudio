// SPDX-License-Identifier: GPL-3.0-only
// Only used by --self-test-binary with the synthetic check_typed.py fixture.
// No key entry, publication handler, script execution or file-writing paths.
static bool binary_mapped(GtkWidget *widget) {
    gint64 end = g_get_monotonic_time() + 3*G_TIME_SPAN_SECOND;
    while (g_get_monotonic_time()<end) {
        g_main_context_iteration(NULL,FALSE);
        if (gtk_widget_get_mapped(widget) && gtk_widget_get_width(widget)>1 &&
            gtk_widget_get_height(widget)>1) return true;
        g_usleep(1000);
    }
    return false;
}

static bool check_binary_controls(BinaryView *v) {
    if (!v->snapshot || v->rows->len!=6 || !v->faces->len || !binary_mapped(v->canvas)) return false;
    gsize length = 0;
    const unsigned char *data = g_bytes_get_data(v->snapshot,&length);
    static const unsigned char opaque[] = {0xfe,0xff,0x00,0x81,0x00};
    bool preserved = false;
    for (gsize i=0;i+sizeof opaque<=length;++i)
        if (!memcmp(data+i,opaque,sizeof opaque)) { preserved=true; break; }
    if (!preserved || v->styles[2].rgb!=0xf0565b || v->styles[3].rgb!=0x0d69ac ||
        v->styles[0].rgb!=-1) return false;
    BinaryRow *deck = g_ptr_array_index(v->rows,3);
    if (deck->vectors[0][0]==2048) {
        GtkWidget *toggle=gtk_widget_get_next_sibling(v->hint);
        if (!v->alternate || !GTK_IS_BUTTON(toggle) || !binary_mapped(toggle)) return false;
        GArray *content=v->faces;
        BsBinaryFit fit=current_fit(v);
        pick(NULL,1,fit.x+320*fit.scale,fit.y+240*fit.scale,v);
        if (!v->selected || v->selected->id!=22) return false;
        zoom(NULL,0,-1,v);
        g_signal_emit_by_name(toggle,"clicked");
        if (!v->showing_all || v->faces==content || v->zoom!=1 ||
            g_strcmp0(gtk_button_get_label(GTK_BUTTON(toggle)),"Fit content")) return false;
        fit=current_fit(v);
        pick(NULL,1,fit.x+320*fit.scale,fit.y+240*fit.scale,v);
        if (!v->selected || v->selected->id!=11) return false;
        g_signal_emit_by_name(toggle,"clicked");
        if (v->showing_all || v->faces!=content ||
            g_strcmp0(gtk_button_get_label(GTK_BUTTON(toggle)),"Fit all")) return false;
        pick(NULL,1,fit.x+320*fit.scale,fit.y+240*fit.scale,v);
        return v->selected && v->selected->id==22;
    }
    if (v->alternate) return false;
    g_signal_emit_by_name(v->buttons[2],"clicked");
    if (!strstr(gtk_label_get_text(GTK_LABEL(v->details)),"#F0565B")) return false;
    reveal_range(v,g_ptr_array_index(v->rows,3),TRUE);
    if (!v->styles[2].selected || !v->styles[3].selected ||
        v->selected->index!=3 || v->anchor->index!=2 ||
        !gtk_widget_has_css_class(v->buttons[2],"selected") ||
        !gtk_widget_has_css_class(v->buttons[3],"selected")) return false;
    reveal_range(v,g_ptr_array_index(v->rows,1),TRUE);
    if (!v->styles[1].selected || !v->styles[2].selected || v->styles[3].selected ||
        v->anchor->index!=2 || v->selected->index!=1) return false;

    fold(v,g_ptr_array_index(v->rows,0));
    if (v->filtered->len!=3 || !v->tree[0].closed) return false;
    gtk_editable_set_text(GTK_EDITABLE(v->search),"main");
    if (v->filtered->len!=1 || !v->buttons[0]) return false;
    g_signal_emit_by_name(v->buttons[0],"clicked");
    if (!v->selected || v->selected->id!=33 || gtk_text_view_get_editable(GTK_TEXT_VIEW(v->source)) ||
        !binary_mapped(v->source)) return false;
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(v->source));
    GtkTextIter start,end;
    gtk_text_buffer_get_bounds(buffer,&start,&end);
    g_autofree char *script = gtk_text_buffer_get_text(buffer,&start,&end,TRUE);
    if (strcmp(script,"-- Épreuve de lecture\nprint(\"Harbor\")\n")) return false;
    // Picking a hidden object must recover the correct row even with reversed PRNT order.
    BsBinaryFit f = current_fit(v);
    pick(NULL,1,f.x+398*f.scale,f.y+240*f.scale,v);
    BinaryRow *r = v->selected;
    if (!r || r->id!=22 || r->index!=2 || r->parent!=4 || r->anchored!=0 || r->collide!=1 ||
        r->available!=31 || r->vectors[0][2]!=1.5 || r->vectors[1][0]!=4 ||
        r->vectors[2][2]!=-1 || r->vectors[4][0]!=1 ||
        gtk_text_buffer_get_char_count(buffer)!=0 || gtk_widget_get_visible(v->source_scroll) ||
        !gtk_widget_has_css_class(v->buttons[2],"selected")) return false;
    g_signal_emit_by_name(v->parent,"clicked");
    if (!v->selected || v->selected->id!=4) return false;
    zoom(NULL,0,-1,v);
    drag_begin(NULL,0,0,v);
    drag_update(NULL,10,5,v);
    f = current_fit(v);
    pick(NULL,1,f.x+320*f.scale,f.y+271*f.scale,v);
    if (!v->selected || v->selected->id!=11 || v->selected->anchored!=1) return false;
    reset(NULL,v);
    f = current_fit(v);
    pick(NULL,1,f.x+f.scale,f.y+f.scale,v);
    return !v->selected && v->zoom==1 && v->pan_x==0 && v->pan_y==0;
}

bool bs_binary_test_view(void) {
    GtkWidget *dock=bs_binary_dock();
    if (!dock || gtk_widget_get_root(dock)!=GTK_ROOT(bs_owner())) return false;
    BinaryView *v=g_object_get_data(G_OBJECT(dock),"binary-view");
    if (!v || !binary_mapped(dock) || !check_binary_controls(v)) return false;
    g_signal_emit_by_name(v->close,"clicked");
    return !bs_binary_dock();
}
