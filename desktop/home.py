#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-only
"""BloodStudio desktop launcher for Linux. No server, auto-install or network."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

import gi
gi.require_version("Gtk", "4.0")
gi.require_version("Gdk", "4.0")
from gi.repository import Gio, GLib, Gtk, Gdk

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
STYLE = b"""
window {background: #102632; color: #f3fbff;}
.kicker {color:#81dccc; font-weight:700; letter-spacing: 1.8px; font-size:12px;}
headerbar {background:#0b1c28; color:#d5e4ec; border:none;}
headerbar button {color:#d5e4ec;}
.hero {font-size:32px; font-weight:800;}
.muted {color:#b4cad3; font-size:13px;}
button.tile {background:#193644; color:#f4fcff; border:1px solid #33515d;
             padding:14px 18px; border-radius:12px; box-shadow:none;}
button.tile:hover {background:#214858; border:1px solid #81dccc;}
button.primary {background:#9df2df; border-color:#9df2df; color:#0a2b35;}
button.primary:hover {background:#b3f8e9;}
button.primary .muted {color:#225356;}
.name {font-size:16px; font-weight:bold;}
button.link {color:#a1e5d7; padding:6px; background:transparent; border:none;}
"""


def desktop_file(args):
    def quoted(x):
        # Escape the Exec grammar, then the desktop entry string grammar.
        s = str(x)
        if any(c in s for c in '\n\r\x00'):
            raise ValueError('Chemin incompatible avec le raccourci')
        for c in ('\\', '"', '$', chr(96)):
            s = s.replace(c, '\\' + c)
        return '"' + s.replace('%', '%%').replace('\\', '\\\\') + '"'

    cmd = ' '.join(map(quoted, [sys.executable, '-B', HERE / 'home.py', *args]))
    return ('[Desktop Entry]\nType=Application\nName=BloodStudio\n'
            'Comment=Édition de scènes et de scripts Luau\n'
            f'Exec={cmd}\nIcon={ROOT / "docs/media/bloodstudio.png"}\n'
            'Terminal=false\nCategories=Development;GTK;\n')


def label(text, style):
    x = Gtk.Label(label=text, xalign=0, wrap=True)
    x.add_css_class(style)
    return x


class Launcher(Gtk.Application):
    def __init__(self, args):
        super().__init__(application_id='io.github.BloodStudio.Home',
                         flags=Gio.ApplicationFlags.NON_UNIQUE)
        self.args = args

    def do_activate(self):
        css = Gtk.CssProvider()
        css.load_from_data(STYLE)
        Gtk.StyleContext.add_provider_for_display(Gdk.Display.get_default(), css, 600)
        self.window = Gtk.ApplicationWindow(application=self, title="BloodStudio")
        self.window.set_default_size(546, -1)
        self.box = box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=11)
        for side in ('top', 'bottom', 'start', 'end'):
            getattr(box, 'set_margin_' + side)(26)
        brand = Gtk.Box(spacing=10)
        icon = Gtk.Image.new_from_file(str(ROOT / "docs/media/bloodstudio.png"))
        icon.set_pixel_size(32)
        brand.append(icon)
        brand.append(label("BLOODSTUDIO    /    ATELIER LOCAL", "kicker"))
        box.append(brand)
        box.append(label("Ouvrir un espace", "hero"))
        if self.args.project:
            self.tile(self.args.name, "Modifier les sources de travail, construire et tester",
                      "text-editor-symbolic", lambda: self.start('project.py', self.args.project))
        self.tile("Éditeur de scènes", "Créer, déplacer et redimensionner des blocs",
                  "applications-graphics-symbolic", lambda: self.start('bloodstudio.py'))
        if self.args.place:
            self.tile("Inspecter la place", "Lire le fichier de référence sans le modifier",
                      "document-properties-symbolic", lambda: self.start('bloodstudio.py', self.args.place))
        example = ROOT / 'examples/JumpLab/JumpLab.project.json'
        if example.is_file() and not self.args.project:
            self.tile("Défi Jump Lab", "Modifie la hauteur du saut dans Jump.server.luau",
                      "applications-science-symbolic", lambda: self.start('project.py', example))
        self.tile("Autre projet Rojo…", "Choisir un fichier .project.json dans une copie locale",
                  "folder-open-symbolic", self.choose)
        if self.args.report.is_file():
            self.tile("Performances", "Comparer les mesures et simuler les tours IA",
                      "utilities-system-monitor-symbolic", self.report)
        link = Gtk.Button(label="Ajouter au menu des applications")
        link.add_css_class('link')
        link.set_halign(Gtk.Align.START)
        link.connect('clicked', lambda _: self.install())
        box.append(link)
        self.status = label("Travail local. Aucune publication automatique.", "muted")
        box.append(self.status)
        self.window.set_child(box)
        self.window.present()

    def tile(self, title, detail, icon, action):
        button = Gtk.Button()
        button.add_css_class("tile")
        if not hasattr(self, 'first'):
            button.add_css_class("primary")
            self.first = button
        row = Gtk.Box(spacing=15)
        img = Gtk.Image.new_from_icon_name(icon)
        img.set_pixel_size(24)
        row.append(img)
        texts = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=3, hexpand=True)
        texts.append(label(title, 'name'))
        texts.append(label(detail, 'muted'))
        row.append(texts)
        row.append(Gtk.Image.new_from_icon_name("go-next-symbolic"))
        button.set_child(row)
        button.connect('clicked', lambda _: action())
        self.box.append(button)

    def start(self, script, *params):
        try:
            if not os.access(os.getenv("BLOODSTUDIO_BIN", ROOT / 'build/bloodstudio'), os.X_OK):
                raise OSError("Moteur BloodStudio absent ou non exécutable. Vérifie le dossier extrait.")
            for p in params:
                if not p.is_file():
                    raise OSError(f"Fichier absent · {p}")
            env = os.environ.copy()
            env.pop("BLOODSTUDIO_POSTPROCESS", None)
            if script == 'project.py' and self.args.postprocess and params[0] == self.args.project:
                env["BLOODSTUDIO_POSTPROCESS"] = self.args.postprocess
            paths = [str(Path.home() / sub) for sub in ('.local/bin', '.rokit/bin')]
            env["PATH"] = os.pathsep.join([env.get("PATH", os.defpath), *paths])
            proc = subprocess.Popen([sys.executable, '-B', HERE / script, *params],
                                    cwd=ROOT, env=env)
            self.status.set_text("Ouverture dans une fenêtre séparée.")
            def check():
                code = proc.poll()
                if code is None:
                    return True
                self.status.set_text("Fenêtre fermée." if not code else
                                     "Échec de l’ouverture. Vérifie GTK 4, GtkSourceView 5 et le fichier choisi.")
                return False
            GLib.timeout_add(800, check)
        except OSError as exc:
            self.status.set_text(str(exc))

    def choose(self):
        dialog = Gtk.FileDialog(title="Ouvrir une copie de projet Rojo")
        filt = Gtk.FileFilter()
        filt.add_pattern('*.project.json')
        filters = Gio.ListStore.new(Gtk.FileFilter)
        filters.append(filt)
        dialog.set_filters(filters)
        def done(d, result):
            try:
                path = d.open_finish(result).get_path()
                if path:
                    self.start("project.py", Path(path))
            except GLib.Error:
                return
        dialog.open(self.window, None, done)

    def report(self):
        try:
            Gio.AppInfo.launch_default_for_uri(self.args.report.resolve().as_uri(), None)
        except GLib.Error as exc:
            self.status.set_text(str(exc))

    def install(self):
        folder = Path(GLib.get_user_data_dir()) / "applications"
        target = folder / 'io.github.BloodStudio.Home.desktop'
        try:
            folder.mkdir(parents=True, exist_ok=True)
            data = desktop_file(sys.argv[1:])
            if not target.exists():
                with target.open('x', encoding='utf-8') as fp:
                    fp.write(data)
            elif target.read_text() != data:
                raise OSError(f"Un autre raccourci existe déjà dans {folder}.")
            self.status.set_text("BloodStudio est dans le menu. Garde ce dossier à son emplacement.")
        except (OSError, ValueError) as exc:
            self.status.set_text(str(exc))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path)
    parser.add_argument('--name', default='Projet Luau')
    parser.add_argument('--place', type=Path)
    parser.add_argument('--postprocess', help='Trusted local Lune script relative to the selected project')
    parser.add_argument('--report', type=Path, default=ROOT / 'build' / 'Comparatif.html')
    raise SystemExit(Launcher(parser.parse_args()).run([sys.argv[0]]))
