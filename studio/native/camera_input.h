// SPDX-License-Identifier: GPL-3.0-only
// Shared by the editable canvas and its read-only binary dock.
#pragma once
#include <math.h>
#include <stdbool.h>

// GTK reports positive down, Rustudio positive toward the scene. The
// viewport converts 40 logical scroll points to a notch (mech.rs).
static inline double bs_wheel_notches(double dy, bool surface) {
    if (!isfinite(dy) || fabs(dy)>1e7) return 0;
    return surface ? -dy/40.0 : -dy;
}

typedef struct {
    double notches, x, y;
    bool fine;
} BsWheel;

static inline BsWheel bs_wheel_input(GtkEventControllerScroll *scroll, double dy,
                                    double width, double height, double left,
                                    double top, double scale) {
    BsWheel w={bs_wheel_notches(dy,scroll &&
        gtk_event_controller_scroll_get_unit(scroll)==GDK_SCROLL_UNIT_SURFACE),
        width*0.5,height*0.5,false};
    if (!scroll || !w.notches || scale<=0) return w;
    GtkEventController *controller=GTK_EVENT_CONTROLLER(scroll);
    w.fine=(gtk_event_controller_get_current_event_state(controller)&GDK_SHIFT_MASK)!=0;
    GtkWidget *canvas=gtk_event_controller_get_widget(controller);
    GtkNative *native=gtk_widget_get_native(canvas);
    GdkEvent *event=gtk_event_controller_get_current_event(controller);
    double x,y,tx,ty;
    if (!event || !native || gdk_event_get_surface(event)!=gtk_native_get_surface(native) ||
        !gdk_event_get_position(event,&x,&y)) return w;
    // Match GTK's event translation from the native surface into the
    // window, then let GTK account for nested panes and widget transforms.
    gtk_native_get_surface_transform(native,&tx,&ty);
    graphene_point_t from=GRAPHENE_POINT_INIT((float)(x-tx),(float)(y-ty)), to;
    if (!gtk_widget_compute_point(GTK_WIDGET(native),canvas,&from,&to)) return w;
    x=(to.x-left)/scale;
    y=(to.y-top)/scale;
    if (x>=0 && y>=0 && x<width && y<height) { w.x=x; w.y=y; }
    return w;
}
