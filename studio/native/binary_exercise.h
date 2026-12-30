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
    BinaryRow *beacon = g_ptr_array_index(v->rows,2);
    if (!g_strcmp0(v->filename,"Crossing.rbxl")) {
        if (v->toggle || deck->locked!=0 || beacon->locked!=0) return false;
        // A single face order cannot pass both clicks.
        BsBinaryFit f=current_fit(v);
        pick(NULL,1,f.x+280*f.scale,f.y+240*f.scale,v);
        if (v->selected!=beacon || !v->styles[2].selected) return false;
        pick(NULL,1,f.x+360*f.scale,f.y+240*f.scale,v);
        return v->selected==deck && v->styles[3].selected;
    }
    if (!deck->has_transparency || !beacon->has_transparency ||
        v->styles[3].transparency!=0.25 || v->styles[2].transparency!=beacon->transparency ||
        v->styles[2].locked!=(beacon->locked==1) || v->styles[3].locked!=(deck->locked==1)) return false;
    if (!g_strcmp0(v->filename,"Wide.rbxl")) {
        if (deck->vectors[0][0]!=2048 || beacon->transparency!=0.625) return false;
        if (deck->locked!=-1 || beacon->locked!=-1) return false;
        if (!v->toggle || !binary_mapped(v->toggle)) return false;
        BsBinaryFit fit=current_fit(v);
        pick(NULL,1,fit.x+320*fit.scale,fit.y+240*fit.scale,v);
        return v->selected==beacon;
    }
    if (v->toggle) return false;
    BsBinaryFit initial=current_fit(v);
    if (!g_strcmp0(v->filename,"Locked.rbxl")) {
        // The same projected point normally selects Beacon. A locked Beacon
        // is reachable from Explorer, but must never win the canvas click.
        if (deck->locked!=0 || beacon->locked!=1 || beacon->transparency!=0.625) return false;
        g_signal_emit_by_name(v->buttons[2],"clicked");
        if (v->selected!=beacon || !strstr(gtk_label_get_text(GTK_LABEL(v->details)),"Locked  true")) return false;
        pick(NULL,1,initial.x+398*initial.scale,initial.y+240*initial.scale,v);
        if (v->selected==beacon) return false;
        pick(NULL,1,initial.x+320*initial.scale,initial.y+271*initial.scale,v);
        return v->selected==deck;
    }
    if (beacon->locked!=0 || deck->locked!=1) return false;
    if (!g_strcmp0(v->filename,"Invisible.rbxl")) {
        if (beacon->transparency!=1) return false;
        pick(NULL,1,initial.x+398*initial.scale,initial.y+240*initial.scale,v);
        return v->selected==beacon && strstr(gtk_label_get_text(GTK_LABEL(v->details)),"Transparency  1");
    }
    if (beacon->transparency!=0.625) return false;
    g_signal_emit_by_name(v->buttons[2],"clicked");
    const char *details=gtk_label_get_text(GTK_LABEL(v->details));
    if (!strstr(details,"#F0565B") || !strstr(details,"Locked  false") ||
        !strstr(details,"Transparency  0.625")) return false;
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
    gtk_text_buffer_select_range(buffer,&end,&start);
    gtk_editable_set_text(GTK_EDITABLE(v->search),"mai");
    if (!gtk_text_buffer_get_has_selection(buffer)) return false;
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
    f = current_fit(v);
    pick(NULL,1,f.x+320*f.scale,f.y+271*f.scale,v);
    if (v->selected) return false;
    g_signal_emit_by_name(v->buttons[3],"clicked");
    if (v->selected!=deck || deck->anchored!=1 || !v->styles[3].selected) return false;
    f = current_fit(v);
    pick(NULL,1,f.x+f.scale,f.y+f.scale,v);
    return !v->selected;
}

// Return to Blood for each camera mutation, just as the real input loop
// does. A pass cannot be reported until the projection is consumed.
static bool centered(BinaryView *v, guint index) {
    BsBinaryFit f=current_fit(v);
    return bs_binary_pick((const BsBinaryFace *)v->faces->data,v->faces->len,f,
                          f.x+320*f.scale,f.y+240*f.scale,v->styles,v->rows->len)==index;
}

static double span_x(BinaryView *v,guint row) {
    double lo=INFINITY,hi=-INFINITY;
    for (guint i=0;i<v->faces->len;++i) {
        const BsBinaryFace *f=&g_array_index(v->faces,BsBinaryFace,i);
        if (f->index!=row) continue;
        for (int j=0;j<8;j+=2) {
            if (f->xy[j]<lo) lo=f->xy[j];
            if (f->xy[j]>hi) hi=f->xy[j];
        }
    }
    return hi-lo;
}

int32_t bs_binary_test_view(void) {
    GtkWidget *dock=bs_binary_dock();
    if (!dock || gtk_widget_get_root(dock)!=GTK_ROOT(bs_owner())) return 0;
    BinaryView *v=bs_binary_current();
    if (!v || !binary_mapped(dock)) return 0;
    unsigned step=v->test_step++;
    if (!step && !check_binary_controls(v)) return 0;
    if (v->toggle) {
        if (step==0) {
            zoom(NULL,0,-1,v);
            g_signal_emit_by_name(v->toggle,"clicked");
            return bs_binary_pending() ? 2 : 0;
        }
        if (step==1) {
            if (!v->showing_all || !centered(v,3) ||
                g_strcmp0(gtk_button_get_label(GTK_BUTTON(v->toggle)),"Fit content")) return 0;
            g_signal_emit_by_name(v->toggle,"clicked");
            return bs_binary_pending() ? 2 : 0;
        }
        if (step!=2 || v->showing_all || !centered(v,2) ||
            g_strcmp0(gtk_button_get_label(GTK_BUTTON(v->toggle)),"Fit all")) return 0;
    } else if (!g_strcmp0(v->filename,"Crossing.rbxl")) {
        if (step==0) {
            zoom(NULL,0,-0.1,v);
            drag_begin(NULL,0,0,v);
            drag_update(NULL,9,5,v);
            return bs_binary_pending() ? 2 : 0;
        }
        if (step>2 || !check_binary_controls(v)) return 0;
        if (step==1) return bs_binary_pending() ? 2 : 0;
        if (bs_binary_pending()) return 0;
    } else if (!g_strcmp0(v->filename,"Harbor.rbxl")) {
        switch (step) {
        case 0:
            reveal(v,g_ptr_array_index(v->rows,2));
            gtk_widget_grab_focus(v->search);
            if (bs_binary_focus_key(dock) || bs_binary_pending()) return 0;
            gtk_widget_grab_focus(v->buttons[2]);
            if (bs_binary_camera_key(dock,GDK_KEY_minus)) return 0;
            if (!bs_binary_focus_key(dock) || !bs_binary_pending()) return 0;
            return 2;
        case 1:
            if (!centered(v,2) || !v->styles[2].selected ||
                span_x(v,2)<130 || span_x(v,2)>133) return 0;
            orbit_begin(NULL,0,0,v);
            orbit_update(NULL,-90,-45,v);
            orbit_update(NULL,-360,-180,v);
            return bs_binary_pending() ? 2 : 0;
        case 2:
            // Quarter turn to an end view, looking down the world X axis.
            if (!centered(v,2) || span_x(v,2)<120 || span_x(v,2)>123) return 0;
            bs_motion_wheel(&v->motion,1,true);
            return 2;
        case 3:
            if (!centered(v,2) || span_x(v,2)<125 || span_x(v,2)>127) return 0;
            gtk_widget_grab_focus(v->canvas);
            return bs_binary_camera_key(dock,GDK_KEY_plus) && bs_binary_pending() ? 2 : 0;
        case 4:
            if (!centered(v,2) || span_x(v,2)<291 || span_x(v,2)>294) return 0;
            drag_begin(NULL,0,0,v);
            drag_update(NULL,300,0,v);
            return bs_binary_pending() ? 2 : 0;
        case 5:
            if (centered(v,2) || !v->styles[2].selected) return 0;
            return bs_binary_camera_key(dock,GDK_KEY_0) && bs_binary_pending() ? 2 : 0;
        case 6:
            if (centered(v,2) || span_x(v,2)<51 || span_x(v,2)>54) return 0;
            fold(v,g_ptr_array_index(v->rows,1));
            if (!v->tree[1].closed || !v->styles[1].selected) return 0;
            g_signal_emit_by_name(v->focus,"clicked");
            if (!bs_binary_in_focus(v,2) || !bs_binary_in_focus(v,3) ||
                bs_binary_in_focus(v,4) || v->styles[2].selected) return 0;
            return bs_binary_pending() ? 2 : 0;
        case 7:
            if (!v->tree[1].closed || span_x(v,2)<51 || span_x(v,2)>54) return 0;
            reveal(v,g_ptr_array_index(v->rows,5));
            bs_motion_wheel(&v->motion,1,true);
            return 2;
        case 8:
            if (span_x(v,2)<53.3 || span_x(v,2)>53.8) return 0;
            g_signal_emit_by_name(v->focus,"clicked");
            return bs_binary_pending() ? 2 : 0;
        case 9:
            if (span_x(v,2)<53.3 || span_x(v,2)>53.8 || !v->selected || v->selected->index!=5 ||
                !gtk_widget_get_visible(v->source_scroll) ||
                !strstr(gtk_label_get_text(GTK_LABEL(v->hint)),"No supported parts")) return 0;
            break;
        default: return 0;
        }
    }
    orbit_begin(NULL,0,0,v);
    orbit_update(NULL,20,10,v);
    if (!bs_binary_pending()) return 0;
    g_signal_emit_by_name(v->close,"clicked");
    return !bs_binary_dock() && !bs_binary_pending();
}
