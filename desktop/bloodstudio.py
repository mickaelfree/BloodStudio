#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""BloodStudio desktop frontend for GTK 4."""
from __future__ import annotations

import math
from pathlib import Path
import sys

import gi
gi.require_version("Gtk", "4.0")
gi.require_version("Gdk", "4.0")
gi.require_foreign("cairo")
from gi.repository import Gdk, Gio, GLib, Gtk, Pango

from editor import Document, EditorError, HERE, FORMATS, Part, number
from viewport import View, offset, report_items, ink, line

V, H = Gtk.Orientation.VERTICAL, Gtk.Orientation.HORIZONTAL
ALT = Gdk.ModifierType.ALT_MASK
CTRL = Gdk.ModifierType.CONTROL_MASK
SHIFT = Gdk.ModifierType.SHIFT_MASK
ERRORS = (OSError, EditorError, ValueError, OverflowError)


def style(widget, names):
    for name in names.split():
        widget.add_css_class(name)
    return widget


def box(direction, gap=8, classes=""):
    return style(Gtk.Box(orientation=direction, spacing=gap), classes)


def label(value="", classes="", expand=False, wrap=False):
    item = Gtk.Label(label=value, xalign=0, hexpand=expand, wrap=wrap)
    if not wrap:
        item.set_ellipsize(Pango.EllipsizeMode.END)
    return style(item, classes)


def button(title, callback, icon="", tip="", classes=""):
    item = Gtk.Button()
    if icon:
        row = box(H, 7)
        row.append(Gtk.Image.new_from_icon_name(icon))
        if title:
            row.append(Gtk.Label(label=title))
        item.set_child(row)
    else:
        item.set_label(title)
    if tip:
        item.set_tooltip_text(tip)
        item.update_property([Gtk.AccessibleProperty.LABEL], [tip])
    item.connect("clicked", lambda *_: callback())
    return style(item, classes + (" icon" if not title else ""))


def divider():
    return Gtk.Separator(orientation=H)


def mark(area, cr, w, h):
    # Small three-face cube, keyed to the selected block in the viewport.
    cr.scale(w / 28, h / 28)
    for points, color in [
        ([(2, 8), (14, 1), (26, 8), (14, 15)], "ffb092"),
        ([(2, 10), (13, 16.5), (13, 28), (2, 21)], "ec735f"),
        ([(26, 10), (15, 16.5), (15, 28), (26, 21)], "b94747"),
    ]:
        cr.move_to(*points[0])
        for point in points[1:]:
            cr.line_to(*point)
        cr.close_path()
        ink(cr, color)
        cr.fill()


class Window(Gtk.ApplicationWindow):
    def __init__(self, app, path=None):
        super().__init__(application=app, title="BloodStudio")
        self.add_css_class("blood")
        self.set_default_size(1250, 770)
        self.doc = Document()
        self.view = View()
        self.step = .5
        self.shift = (0, 0, 0)
        self.changing = False
        self.closing = False
        self.rows = {}
        self.set_titlebar(self.header())
        content = box(V, 0)
        self.set_child(content)
        content.append(self.toolbar())
        body = box(H, 0)
        content.append(body)
        self.left = self.explorer()
        body.append(self.left)
        self.area = self.canvas()
        body.append(self.area)
        self.right = self.inspector()
        body.append(self.right)
        footer = box(H, 18, "footer")
        self.message = label("", expand=True)
        self.count = label("", "mint strong")
        footer.append(self.message)
        footer.append(self.count)
        content.append(footer)
        keys = Gtk.EventControllerKey()
        keys.connect("key-pressed", self.key)
        self.add_controller(keys)
        self.connect("close-request", self.close_request)
        self.change_doc(Document.create((HERE / "example.scene").read_text(encoding="utf-8"), "Passerelle"))
        if path:
            GLib.idle_add(self.open_path, path)

    def header(self):
        bar = Gtk.HeaderBar()
        title = box(H, 9)
        logo = Gtk.DrawingArea(content_width=24, content_height=25)
        logo.set_draw_func(mark)
        title.append(logo)
        title.append(label("BloodStudio", "brand"))
        bar.pack_start(title)
        self.filename = label("", "strong")
        self.filename.set_max_width_chars(28)
        bar.set_title_widget(self.filename)
        bar.pack_start(button("Nouveau", self.new_doc, "document-new-symbolic", "Nouvelle scène  ·  Ctrl+N", "flat"))
        bar.pack_start(button("Ouvrir", self.open_dialog, "document-open-symbolic", "Ouvrir un fichier  ·  Ctrl+O", "flat"))
        self.save_btn = button("Enregistrer", self.save, "document-save-symbolic", "Enregistrer la scène  ·  Ctrl+S")
        self.export_btn = button("Exporter", lambda: self.save_as(True), "document-send-symbolic", "Exporter en RBXLX  ·  Ctrl+E", "primary")
        bar.pack_end(self.export_btn)
        bar.pack_end(self.save_btn)
        return bar

    def toolbar(self):
        row = box(H, 7, "bar")
        self.undo_btn = button("", lambda: self.change(self.doc.undo), "edit-undo-symbolic", "Annuler  ·  Ctrl+Z")
        self.redo_btn = button("", lambda: self.change(self.doc.undo, True), "edit-redo-symbolic", "Rétablir  ·  Ctrl+Y")
        self.add_btn = button("Ajouter", self.add, "list-add-symbolic", "Nouveau bloc  ·  A", "mint")
        self.copy_btn = button("Dupliquer", self.duplicate, "edit-copy-symbolic", "Dupliquer  ·  Ctrl+D")
        self.remove_btn = button("", self.delete, "user-trash-symbolic", "Supprimer le bloc  ·  Suppr")
        for item in (self.undo_btn, self.redo_btn, self.add_btn, self.copy_btn, self.remove_btn):
            row.append(item)
        row.append(label("", expand=True))
        self.snap = Gtk.DropDown.new_from_strings(["0,1", "0,25", "0,5", "1", "2", "5"])
        self.snap.set_selected(2)
        self.snap.connect("notify::selected", self.set_step)
        row.append(label("Pas", "subtle"))
        row.append(self.snap)
        self.zoom_out = button("", lambda: self.zoom(1/1.2), "zoom-out-symbolic", "Réduire")
        self.zoom_in = button("", lambda: self.zoom(1.2), "zoom-in-symbolic", "Agrandir")
        self.fit_btn = button("Cadrer", self.fit, "zoom-fit-best-symbolic", "Cadrer la scène  ·  F")
        for item in (self.zoom_out, self.zoom_in, self.fit_btn):
            row.append(item)
        row.append(button("", self.help, "help-about-symbolic", "Aide et raccourcis  ·  F1", "flat"))
        return row

    def explorer(self):
        side = box(V, 11, "side")
        side.set_size_request(184, -1)
        self.explorer_title = label("EXPLORATEUR", "label")
        side.append(self.explorer_title)
        self.filter = Gtk.SearchEntry(placeholder_text="Filtrer…")
        self.filter.set_property("max-width-chars", 15)
        self.filter.connect("search-changed", self.search)
        side.append(self.filter)
        self.listbox = Gtk.ListBox()
        self.listbox.connect("row-selected", self.row_selected)
        scroller = Gtk.ScrolledWindow(vexpand=True)
        scroller.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)
        scroller.set_child(self.listbox)
        side.append(scroller)
        side.append(divider())
        side.append(button("Exemple", self.example, "view-grid-symbolic", "Charger la passerelle de démonstration", "flat"))
        return side

    def inspector(self):
        panel = box(V, 12, "side")
        panel.append(label("PROPRIÉTÉS", "label"))
        self.current = label("", "title")
        self.current.set_max_width_chars(20)
        panel.append(self.current)
        self.info = label("", "subtle", wrap=True)
        self.info.set_max_width_chars(23)
        panel.append(self.info)
        self.inputs = []
        self.fields = box(V, 15)
        panel.append(self.fields)
        for group, action in [("Position", "Déplacer"), ("Dimensions", "Redimensionner")]:
            self.fields.append(divider())
            self.fields.append(label(group, "strong"))
            grid = Gtk.Grid(column_spacing=6, column_homogeneous=True)
            entries = []
            for i, (axis, color) in enumerate(zip("XYZ", ["accent", "mint", "blue"])):
                field = Gtk.Entry(width_chars=4, max_width_chars=7, hexpand=True)
                field.set_tooltip_text(group + " · " + axis + " (studs)")
                field.connect("activate", lambda _, resize=bool(self.inputs): self.apply(resize))
                cell = box(V, 5)
                cell.append(label(axis, color + " strong"))
                cell.append(field)
                grid.attach(cell, i, 0, 1, 1)
                entries.append(field)
            self.inputs.append(entries)
            self.fields.append(grid)
            self.fields.append(button(action, lambda resize=group == "Dimensions": self.apply(resize)))
        panel.append(divider())
        self.hint = label("", "hint", wrap=True)
        self.hint.set_max_width_chars(23)
        panel.append(self.hint)
        panel.append(Gtk.Box(vexpand=True))
        panel.append(button("Vers Rustudio", self.rustudio, "external-link-symbolic", "Ouvrir une copie avec Rustudio"))
        scroll = Gtk.ScrolledWindow(vexpand=True)
        scroll.set_size_request(249, -1)
        scroll.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)
        scroll.set_child(panel)
        return scroll

    def canvas(self):
        area = Gtk.DrawingArea(hexpand=True, vexpand=True, focusable=True)
        area.set_size_request(320, 290)
        area.set_draw_func(lambda widget, cr, w, h: self.view.draw(cr, w, h, self.doc, self.shift))
        drag = Gtk.GestureDrag(button=1)
        drag.connect("drag-begin", self.drag_begin)
        drag.connect("drag-update", self.drag_move)
        drag.connect("drag-end", self.drag_end)
        area.add_controller(drag)
        for btn in (2, 3):
            pan = Gtk.GestureDrag(button=btn)
            pan.connect("drag-begin", self.start_pan)
            pan.connect("drag-update", self.pan)
            area.add_controller(pan)
        wheel = Gtk.EventControllerScroll.new(Gtk.EventControllerScrollFlags.VERTICAL)
        wheel.connect("scroll", lambda _, x, y: self.zoom(1.12 ** -max(-4, min(y, 4))))
        area.add_controller(wheel)
        return area

    def alert(self, title, detail):
        Gtk.AlertDialog(message=title, detail=detail).show(self)

    def help(self):
        self.alert("Commandes de l’éditeur",
                   "Clic sur un bloc pour le sélectionner. Glisse pour le déplacer sur X et Z, ou maintiens Maj pour régler sa hauteur. Clic droit et glisser pour naviguer, molette pour zoomer.\n\n"
                   "A   Ajouter un bloc     F   Cadrer\nFlèches   Déplacer     Page ↑ / ↓   Hauteur\nCtrl+D   Dupliquer     Suppr   Retirer\nCtrl+Z / Ctrl+Y   Annuler et rétablir\nCtrl+Maj+S   Enregistrer sous…\nCtrl+E   Exporter en RBXLX\n\n"
                   "Les documents Roblox externes sont consultables en lecture seule. Seuls les exports exacts de BloodStudio se rouvrent en édition.")

    def discard(self, action):
        if not self.doc.dirty:
            action()
            return
        dialog = Gtk.AlertDialog(message="Quitter cette scène sans enregistrer ?",
                                 detail="Les modifications depuis le dernier enregistrement seront perdues.",
                                 buttons=["Annuler", "Abandonner les modifications"], cancel_button=0, default_button=0)
        def done(dialog, result):
            try:
                if dialog.choose_finish(result) == 1:
                    action()
            except GLib.Error:
                pass
        dialog.choose(self, None, done)

    def close_request(self, *_):
        if self.closing or not self.doc.dirty:
            return False
        def close():
            self.closing = True
            self.close()
        self.discard(close)
        return True

    def change_doc(self, doc):
        self.doc = doc
        self.shift = (0, 0, 0)
        self.filter.set_text("")
        self.view.reset()
        self.refresh("Lecture seule • L’original est préservé." if doc.readonly else
                     "Glisser pour déplacer   ·   Maj pour la hauteur   ·   Clic droit pour naviguer")
        self.area.grab_focus()

    def new_doc(self):
        self.discard(lambda: self.load(Document.create))

    def example(self):
        self.discard(lambda: self.load(lambda: Document.create((HERE / "example.scene").read_text(encoding="utf-8"), "Passerelle")))

    def load(self, build):
        try:
            self.change_doc(build())
        except ERRORS as e:
            self.alert("Ouverture impossible", str(e))

    def open_path(self, path):
        self.load(lambda: Document.open(path))
        return False

    def open_dialog(self):
        self.discard(self.choose_file)

    def choose_file(self):
        dialog = Gtk.FileDialog(title="Ouvrir une scène ou un fichier Roblox")
        kinds = Gtk.FileFilter()
        kinds.set_name("Scènes et fichiers Roblox")
        for ext in sorted(FORMATS):
            kinds.add_suffix(ext[1:])
        dialog.set_default_filter(kinds)
        def done(dialog, result):
            try:
                path = dialog.open_finish(result).get_path()
                if path:
                    self.open_path(path)
            except GLib.Error:
                pass
        dialog.open(self, None, done)

    def save(self):
        if self.doc.readonly:
            return
        if not self.doc.saved_file:
            return self.save_as()
        self.write(self.doc.saved_file, False)

    def save_as(self, export=False):
        if self.doc.readonly:
            return
        suffix = ".rbxlx" if export else ".scene"
        name = Path(self.doc.title).stem
        if self.doc.origin and self.doc.origin.suffix.lower() == suffix or (self.doc.saved_file and not export):
            name += "-copie"
        dialog = Gtk.FileDialog(title="Exporter en RBXLX" if export else "Enregistrer la scène sous…", initial_name=name + suffix)
        def done(dialog, result):
            try:
                path = dialog.save_finish(result).get_path()
                if path:
                    self.write(Path(path if Path(path).suffix else path + suffix), export)
            except GLib.Error:
                pass
        dialog.save(self, None, done)

    def write(self, path, export):
        try:
            self.doc.save(path, export)
            self.refresh(("Export créé   ·   " if export else "Enregistré   ·   ") + path.name)
        except ERRORS as e:
            self.alert("Enregistrement impossible", str(e))

    def rustudio(self):
        try:
            self.doc.rustudio_copy()
            self.message.set_text("Copie transmise à Rustudio. L’original est préservé.")
        except ERRORS as e:
            self.alert("Ouverture dans Rustudio impossible", str(e))

    def change(self, action, *args):
        if self.doc.readonly:
            return
        try:
            action(*args)
            self.refresh("Scène mise à jour   ·   Ctrl+Z pour annuler")
            self.area.grab_focus()
        except ERRORS as e:
            self.alert("Modification impossible", str(e))

    def add(self):
        if self.doc.readonly:
            return
        part = self.doc.active
        position = (0, 1, 0) if not part else offset(part.position, (0, part.size[1]/2+1, 0))
        n = len(self.doc.parts) + 1
        names = {p.name for p in self.doc.parts.values()}
        while f"Bloc{n}" in names:
            n += 1
        self.change(self.doc.change, Part(0, f"Bloc{n}", position, (2, 2, 2)).add())

    def duplicate(self):
        part = self.doc.active
        if part:
            pos = offset(part.position, (part.size[0] + self.step, 0, 0))
            self.change(self.doc.change, Part(0, part.name + "_copie", pos, part.size).add())

    def delete(self):
        if self.doc.active:
            self.change(self.doc.change, "delete")

    def apply(self, resize):
        try:
            fields = self.inputs[int(resize)]
            values = tuple(float(e.get_text().strip().replace(",", ".")) for e in fields)
            if not all(map(math.isfinite, values)):
                raise ValueError()
        except ValueError:
            self.alert("Valeurs invalides", "Saisis trois nombres, avec une virgule ou un point pour les décimales.")
            return
        self.change(self.doc.apply, values, resize)

    def refresh(self, status):
        doc = self.doc
        self.changing = True
        self.filename.set_text(("●  " if doc.dirty else "") + doc.title)
        self.set_title(doc.title + " — BloodStudio")
        self.message.set_text(status)
        self.explorer_title.set_text("CLASSES" if doc.readonly else "EXPLORATEUR")
        self.listbox.remove_all()
        self.rows = {}
        if doc.readonly:
            rows = [(i, name, str(count)) for i, (name, count) in enumerate(report_items(doc.report))]
            self.count.set_text(f"{doc.report['instances']} instances")
        else:
            rows = [(p.id, p.name, "#" + str(p.id)) for p in doc.parts.values()]
            self.count.set_text(f"{len(rows)} bloc" + ("s" if len(rows) != 1 else ""))
        for key, name, suffix in rows:
            item = Gtk.ListBoxRow()
            item.key, item.search = key, name.casefold()
            item.set_tooltip_text(name)
            content = box(H, 7)
            content.append(label("◇" if doc.readonly else "◆", "mint"))
            name_label = label(name, expand=True)
            name_label.set_max_width_chars(14)
            content.append(name_label)
            content.append(label(suffix, "subtle"))
            item.set_child(content)
            self.listbox.append(item)
            self.rows[key] = item
        self.listbox.set_selection_mode(Gtk.SelectionMode.NONE if doc.readonly else Gtk.SelectionMode.SINGLE)
        self.search()
        self.changing = False
        self.sync()

    def sync(self):
        doc = self.doc
        part = doc.active
        self.changing = True
        self.listbox.select_row(self.rows.get(doc.selected))
        self.changing = False
        self.current.set_text("Lecture seule" if doc.readonly else (part.name if part else "Aucun bloc"))
        self.info.set_text("Aperçu de la structure" if doc.readonly else
                           (f"Part   ·   RBX{part.id}   ·   Ancré" if part else "Sélectionne un bloc ou ajoute-en un."))
        self.fields.set_visible(part is not None)
        if part:
            for entries, values in zip(self.inputs, (part.position, part.size)):
                for entry, value in zip(entries, values):
                    entry.set_text(number(value).replace(".", ","))
        self.hint.set_text("Pour éditer le fichier complet, ouvre une copie dans Rustudio. Les scripts ne sont pas exécutés ici." if doc.readonly
                           else "Unités en studs. Les flèches déplacent sur X et Z. Page ↑ et Page ↓ règlent la hauteur.")
        for item in (self.add_btn, self.save_btn, self.export_btn, self.snap, self.fit_btn, self.zoom_in, self.zoom_out):
            item.set_sensitive(not doc.readonly)
        self.undo_btn.set_sensitive(bool(doc.undo_stack))
        self.redo_btn.set_sensitive(bool(doc.redo_stack))
        self.copy_btn.set_sensitive(bool(part))
        self.remove_btn.set_sensitive(bool(part))
        self.area.queue_draw()

    def search(self, *_):
        needle = self.filter.get_text().casefold()
        for row in self.rows.values():
            row.set_visible(needle in row.search)

    def row_selected(self, widget, row):
        if row and not self.changing and not self.doc.readonly:
            self.doc.selected = row.key
            self.sync()
            self.area.grab_focus()

    def drag_begin(self, gesture, x, y):
        self.area.grab_focus()
        if self.doc.readonly:
            return
        self.doc.selected = self.view.pick(x, y)
        self.vertical = bool(gesture.get_current_event_state() & SHIFT)
        self.sync()

    def drag_move(self, gesture, dx, dy):
        if self.doc.active:
            self.shift = self.view.delta(dx, dy, self.vertical, self.step)
            self.area.queue_draw()

    def drag_end(self, gesture, dx, dy):
        if self.doc.active:
            delta = self.shift
            self.shift = (0, 0, 0)
            if any(delta):
                self.change(self.doc.translate, delta)
            self.area.queue_draw()

    def start_pan(self, *_):
        self.pan_start = self.view.pan

    def pan(self, _, dx, dy):
        self.view.pan = offset(self.pan_start, (dx, dy))
        self.area.queue_draw()

    def set_step(self, *_):
        self.step = (.1, .25, .5, 1, 2, 5)[self.snap.get_selected()]

    def zoom(self, factor):
        if not self.doc.readonly:
            self.view.zoom = min(16, max(.05, self.view.zoom * factor))
            self.area.queue_draw()
        return True

    def fit(self):
        self.view.fit(self.doc.parts)
        self.area.queue_draw()

    def key(self, controller, key, keycode, state):
        name = (Gdk.keyval_name(key) or "").lower()
        if name == "f1":
            self.help()
            return True
        if state & ALT:
            return False
        if state & CTRL and name in ("n", "s", "o", "e"):
            {"n": self.new_doc, "s": self.save_as if state & SHIFT else self.save,
             "o": self.open_dialog, "e": lambda: self.save_as(True)}[name]()
            return True
        if isinstance(self.get_focus(), (Gtk.Text, Gtk.Entry, Gtk.SearchEntry)) or self.doc.readonly:
            return False
        if state & CTRL:
            if name in ("z", "y"):
                self.change(self.doc.undo, name == "y" or bool(state & SHIFT))
            elif name == "d":
                self.duplicate()
            else:
                return False
            return True
        actions = {"a": self.add, "delete": self.delete, "f": self.fit}
        if name in actions:
            actions[name]()
            return True
        shifts = {"left": (-1, 0, 0), "right": (1, 0, 0), "up": (0, 0, -1), "down": (0, 0, 1),
                  "page_up": (0, 1, 0), "page_down": (0, -1, 0)}
        if name in shifts and self.doc.active:
            self.change(self.doc.translate, tuple(d * self.step for d in shifts[name]))
            return True
        return False


def main():
    app = Gtk.Application(application_id="org.bloodstudio.Editor", flags=Gio.ApplicationFlags.NON_UNIQUE)
    def start(app):
        css = Gtk.CssProvider()
        css.load_from_path(str(HERE / "style.css"))
        Gtk.StyleContext.add_provider_for_display(Gdk.Display.get_default(), css, Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION)
        try:
            Window(app, Path(sys.argv[1]) if len(sys.argv) > 1 else None).present()
        except ERRORS as exc:
            parent = Gtk.ApplicationWindow(application=app, title="BloodStudio")
            parent.set_child(label(str(exc), wrap=True))
            parent.present()
    app.connect("activate", start)
    return app.run([sys.argv[0]])


if __name__ == "__main__":
    raise SystemExit(main())
