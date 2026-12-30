#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate the desktop icon header from Rustudio's MIT Tabler fonts.

Run with Python 3 and fontTools:
    python3 tools/tabler.py ../rustudio/assets/tabler

Source revision a00f0eb849499ad604bdab700d1cd259e004e2df.
Only the generated C header and the Tabler license are needed to build.
"""

import argparse
from pathlib import Path
import re
import textwrap

from fontTools.ttLib import TTFont


NATIVE = Path(__file__).resolve().parents[1] / "studio" / "native"
OUTLINE = """
3d-cube-sphere accessible activity adjustments adjustments-alt adjustments-horizontal
alert-circle alert-triangle align-center anchor app-window apps archive armchair arrow-back-up
arrow-bar-up arrow-big-down-lines arrow-big-right arrow-down arrow-forward-up arrow-left
arrow-left-right arrow-narrow-down arrow-narrow-up arrow-right arrow-up arrow-up-left
arrow-up-right arrows-cross arrows-diagonal arrows-exchange arrows-horizontal arrows-maximize
arrows-minimize arrows-move arrows-right arrows-right-left arrows-sort aspect-ratio atom atom-2
award axis-x backpack badge ban bell binary blur bold bolt bolt-off bomb bone bookmark border-all
border-corner-rounded border-outer box box-margin box-model box-model-2 box-multiple box-padding
brand-databricks brand-discord brand-github brand-openai brightness brush brush-off bubble-text
building-bridge-2 bulb camera camera-plus category category-2 category-plus chart-arrows-vertical
chart-bar chart-histogram chart-line check checklist chevron-down chevron-left chevron-right
chevron-up chevrons-down chevrons-left chevrons-right chevrons-up circle circle-check
circle-dashed circle-dot circle-plus circle-x click clipboard clipboard-check clipboard-copy
clipboard-list clipboard-plus clipboard-text clipboard-x clock cloud cloud-download cloud-fog
cloud-lock cloud-plus cloud-share cloud-upload code code-plus color-filter color-picker
color-swatch columns-3 compass connection copy cpu crown cube cube-3d-sphere cursor-text cut
cylinder dashboard database decimal device-desktop device-floppy device-gamepad device-gamepad-2
device-mobile device-mobile-cog device-tablet devices dimensions door dots dots-circle-horizontal
dots-vertical drag-drop droplet droplet-off duplicate edit engine external-link eye eye-check
eye-off file file-3d file-arrow-left file-arrow-right file-code file-code-2 file-description
file-download file-export file-function file-import file-minus file-pencil file-plus file-search
file-settings file-text file-upload file-zip files filter filter-off flag flame focus focus-2
focus-centered folder folder-code folder-minus folder-open folder-plus folder-search folders
forms geometry git-pull-request gradienter grid-3x3 grid-4x4 grid-dots grip-vertical hand-click
hand-finger hand-move hand-stop hanger hanger-2 haze help highlight history home id-badge
indent-increase infinity info-circle keyboard lamp lamp-2 language layers-intersect
layers-subtract layers-union layout-align-center layout-dashboard layout-grid layout-list
layout-sidebar layout-sidebar-right letter-case letter-r line line-dashed line-dotted link
link-plus list list-check list-details list-numbers list-search list-tree loader-2 lock lock-open
magnet mail map-pin maximize menu menu-2 message-2 message-circle message-dots message-report
messages microphone minimize minus mood-smile mountain movie music network note number package
packages paint palette pencil photo photo-check photo-plus photo-search play-card player-pause
player-play player-record player-stop playlist plug plug-connected plus point pointer pointer-off
pointer-pin puzzle puzzle-off question-mark refresh repeat resize restore robot rotate rotate-2
rotate-360 rotate-clockwise rotate-clockwise-2 route route-2 run screenshot script script-plus
search send server server-2 server-cog settings settings-2 settings-cog share shield shirt
shirt-sport shopping-bag shopping-cart skateboarding sparkles spiral square square-check
square-dashed square-dot square-minus square-rotated square-x squares squares-diagonal
squares-selected stack stack-2 stack-3 star steering-wheel sun sun-high table tags target
terminal terminal-2 test-pipe text-size texture thumb-down thumb-up timeline timeline-event
toggle-left tool tools transfer transform trash trash-x trees triangle triangle-square-circle
typography user user-bolt user-circle user-code user-cog user-plus user-square users users-group
variable vector-bezier video volume wave-saw-tool wave-sine wave-square waveform wifi-off world
world-upload world-www x zoom-in zoom-in-area zoom-out zoom-reset
""".split()
FILLED = "player-play player-pause player-stop player-record circle square".split()

# This Tabler release has no Roblox logo. Use a generic, unbranded diamond.
ALIASES = {"brand-roblox": "square-rotated"}
ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"


def encode(font, glyph_name):
    """Three printable characters per vertex. Quantize at most 0.05 px at 24 px."""
    glyf = font["glyf"]
    points, ends, flags = glyf[glyph_name].getCoordinates(glyf)
    if not ends or not all(flags[i] & 1 for i in [0] + [e + 1 for e in ends[:-1]]):
        raise ValueError(f"{glyph_name} needs an on-curve start for every contour")
    result = []
    for i, (x, y) in enumerate(points):
        # Flip around Tabler's ascent. Its font space is 1000 units per em.
        x = round(x * 255 / 1000)
        y = round((900 - y) * 255 / 1000)
        if not (0 <= x <= 255 and 0 <= y <= 255):
            raise ValueError(f"{glyph_name} is outside the expected Tabler em square")
        value = x | y << 8 | (flags[i] & 1) << 16 | (i in ends) << 17
        result.extend(ALPHABET[value >> shift & 63] for shift in (12, 6, 0))
    return "".join(result)


def load(folder, names, suffix=""):
    codes = (folder / f"codepoints{suffix}.txt").read_text(encoding="utf-8")
    keys = {key: int(cp, 16) for key, cp in (line.split() for line in codes.splitlines() if line)}
    with TTFont(folder / f"tabler-icons{suffix}.ttf") as font:
        if font["head"].unitsPerEm != 1000 or font["hhea"].ascent != 900:
            raise ValueError("Unexpected Tabler font metrics")
        cmap = font.getBestCmap()
        return {key + suffix: encode(font, cmap[keys[key]]) for key in sorted(set(names))}


PREAMBLE = """// Generated by tools/tabler.py. Regenerate instead of editing.
// SPDX-License-Identifier: GPL-3.0-only AND MIT
// Tabler path data copyright (c) 2020-2026 Paweł Kuna. See LICENSE-Tabler.
#pragma once
#include <gtk/gtk.h>
#include <string.h>

typedef struct { const char *name, *path; } TablerIcon;
static const TablerIcon tabler_icons[] = {
"""

DRAW = r'''};

// Each triplet encodes two 8-bit coordinates and two TrueType flags.
// The generated data is constant. No external path is ever decoded here.
static unsigned tabler_bits(char c) {
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return c - '0' + 52;
    return c == '+' ? 62 : 63;
}

static const char *tabler_path(const char *name) {
    size_t lo = 0, hi = G_N_ELEMENTS(tabler_icons);
    while (name && lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int order = strcmp(name, tabler_icons[mid].name);
        if (!order) return tabler_icons[mid].path;
        if (order < 0) hi = mid;
        else lo = mid + 1;
    }
    return tabler_icons[@FALLBACK@].path; // question-mark
}

// Convert a quadratic control point to Cairo's cubic representation.
static void tabler_curve(cairo_t *cr, double cx, double cy, double x, double y) {
    double px, py;
    cairo_get_current_point(cr, &px, &py);
    cairo_curve_to(cr, (px + 2*cx)/3, (py + 2*cy)/3, (x + 2*cx)/3, (y + 2*cy)/3, x, y);
}

static void tabler_draw(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer data) {
    if (w <= 0 || h <= 0) return;
    GdkRGBA color;
    gtk_widget_get_color(GTK_WIDGET(area), &color);
    cairo_save(cr);
    gdk_cairo_set_source_rgba(cr, &color);
    double size = MIN(w, h);
    cairo_translate(cr, (w-size)/2, (h-size)/2);
    cairo_scale(cr, size/255, size/255);
    double sx = 0, sy = 0, cx = 0, cy = 0;
    gboolean start = TRUE, control = FALSE;
    for (const char *p = data; *p; p += 3) {
        unsigned v = (tabler_bits(p[0]) << 12) | (tabler_bits(p[1]) << 6) | tabler_bits(p[2]);
        double x = v & 255, y = (v >> 8) & 255;
        if (start) {
            sx = x; sy = y;
            cairo_move_to(cr, x, y);
            start = FALSE;
        } else if (v & 65536) {
            if (control) tabler_curve(cr, cx, cy, x, y);
            else cairo_line_to(cr, x, y);
            control = FALSE;
        } else {
            // Adjacent off-curve vertices imply an on-curve midpoint.
            if (control) tabler_curve(cr, cx, cy, (cx+x)/2, (cy+y)/2);
            cx = x; cy = y; control = TRUE;
        }
        if (v & 131072) {
            if (control) tabler_curve(cr, cx, cy, sx, sy);
            cairo_close_path(cr);
            start = TRUE;
            control = FALSE;
        }
    }
    cairo_fill(cr);
    cairo_restore(cr);
}

static GtkWidget *glyph(const char *name, int pixels) {
    GtkWidget *area = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(area), pixels);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(area), pixels);
    gtk_widget_set_halign(area, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(area, GTK_ALIGN_CENTER);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(area), tabler_draw,
                                   (gpointer)tabler_path(name), NULL);
    return area;
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("assets", type=Path, help="Rustudio's assets/tabler directory")
    args = parser.parse_args()
    license_text = (args.assets / "LICENSE").read_bytes()
    if not license_text.startswith(b"MIT License"):
        raise ValueError("Expected MIT-licensed Tabler assets")
    paths = load(args.assets, OUTLINE)
    paths.update(load(args.assets, FILLED, "-filled"))
    paths.update({alias: paths[target] for alias, target in ALIASES.items()})
    lines = [PREAMBLE]
    for name in sorted(paths):
        if not re.fullmatch(r"[a-z0-9-]+", name):
            raise ValueError(f"Invalid glyph name: {name}")
        lines.append('    {"' + name + '",\n')
        lines.append("\n".join(f'        "{s}"' for s in textwrap.wrap(paths[name], width=108)))
        lines.append("},\n")
    lines.append(DRAW.replace("@FALLBACK@", str(sorted(paths).index("question-mark"))))
    (NATIVE / "tabler.h").write_text("".join(lines), encoding="utf-8")
    (NATIVE / "LICENSE-Tabler").write_bytes(license_text)
    print(f"Wrote {len(paths)} icons")


if __name__ == "__main__":
    main()
