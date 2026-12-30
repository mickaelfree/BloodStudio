# SPDX-License-Identifier: GPL-3.0-only
"""Run the native A/B controller with widget stand-ins, without a display or renderer."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def harness():
    src = (ROOT / "studio/native/photo.h").read_text(encoding="utf-8")
    fields = src[src.index("enum { PHOTO_LIMIT"):src.index("static void photo_notice")]
    controller = src[src.index("static void photo_compare_state"):src.index("// Cancelling")]
    return r"""
#include <assert.h>
#include <stddef.h>
#include <string.h>
typedef unsigned guint;
typedef int gboolean;
typedef void *gpointer;
typedef void GtkWindow, GCancellable, GSubprocess, GBytes;
typedef struct { double value; int enabled; char text[100]; } GtkWidget;
typedef GtkWidget GtkButton;
#define TRUE 1
#define FALSE 0
#define GTK_WIDGET(x) (x)
#define GTK_RANGE(x) (x)
#define GTK_DROP_DOWN(x) (x)
#define GTK_EDITABLE(x) (x)
#define GTK_BUTTON(x) (x)
#define gtk_widget_set_sensitive(w,v) ((w)->enabled=(v))
#define gtk_editable_get_text(w) ((w)->text)
#define gtk_button_set_label(w,s) strcpy((w)->text,(s))
#define gtk_drop_down_get_selected(w) ((guint)(w)->value)
#define gtk_range_get_value(w) ((w)->value)
#define g_strlcpy(d,s,n) do { assert(strlen(s)<(n)); strcpy(d,s); } while (0)
""" + fields + r"""
static int requests;
static void photo_notice(const char *s) { assert(*s); }
static void photo_adjust(GtkWidget *w,gpointer d) {
    assert(!w && !d && !photo.changing);
    photo.output=NULL;
    requests++;
}
#define gtk_drop_down_set_selected(w,v) do { assert(photo.changing); (w)->value=(v); } while (0)
#define gtk_range_set_value(w,v) gtk_drop_down_set_selected(w,v)
#define gtk_editable_set_text(w,s) do { assert(photo.changing); strcpy((w)->text,(s)); } while (0)
""" + controller + r"""
int main(void) {
    GtkWidget pin={0}, swap={0}, title={0}, format={0}, controls[PHOTO_FIELDS]={0};
    photo.pin=&pin;
    photo.swap=&swap;
    photo.format=&format;
    photo.title=&title;
    for (int i=0;i<PHOTO_FIELDS;i++) {
        photo.controls[i]=&controls[i];
        controls[i].value=i ? 50 : 100;
    }
    photo_compare_state();
    assert(!pin.enabled && !swap.enabled);
    photo_compare(&pin,NULL);
    assert(!photo.paired);
    photo.output=&pin;
    memset(title.text,'A',80);
    photo_compare(&pin,NULL);
    assert(photo.paired && photo.editing_b && swap.enabled && !requests);
    format.value=1;
    strcpy(title.text,"Océan");
    for (int i=0;i<PHOTO_FIELDS;i++) controls[i].value=i ? i : 210;
    for (int n=0;n<10;n++) {
        photo.candidate=&swap;
        photo_compare(&swap,NULL);
        assert(requests==n);
        photo.candidate=NULL;
        photo_compare(&swap,NULL);
        photo_compare(&swap,NULL);
        assert(requests==n+1 && !photo.output);
        photo_compare_state();
        assert(!swap.enabled && !pin.enabled);
        int b=n%2;
        assert(photo.editing_b==b && format.value==b);
        assert(b ? !strcmp(title.text,"Océan") : strlen(title.text)==80);
        for (int i=0;i<PHOTO_FIELDS;i++)
            assert(controls[i].value==(b ? (i ? i : 210) : (i ? 50 : 100)));
        photo.output=&pin;
        photo_compare_state();
        assert(swap.enabled && pin.enabled==b);
        assert(!strcmp(swap.text,b ? "Voir A" : "Voir B"));
    }
    return 0;
}
"""


@unittest.skipUnless(shutil.which("cc"), "requires a C17 compiler")
class PhotoVariants(unittest.TestCase):
    def test_variant_controller(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "photo-variants"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-pedantic", "-O2",
                            "-x", "c", "-", "-o", exe], text=True, input=harness(), check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
