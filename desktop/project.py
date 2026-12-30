#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Edit a local Rojo project and build a verified, separate place for Rustudio."""
from __future__ import annotations

import codecs
import hashlib
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import tempfile
import threading
from datetime import datetime

DEFAULT_ENGINE = Path(__file__).resolve().parents[1] / "build" / "bloodstudio"


class ProjectError(Exception):
    pass


class Conflict(ProjectError):
    pass


def _local(root, path):
    if not path.is_relative_to(root) or path.resolve() != path:
        raise ProjectError("Chemin extérieur au projet ou lien symbolique refusé.")


def _revision(path):
    if path.is_symlink():
        raise ProjectError("Lien symbolique refusé.")
    if not path.exists():
        return None
    if not path.is_file():
        raise ProjectError("Le chemin ne désigne pas un fichier ordinaire.")
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def _write(path, data, check=None, mode=0o600):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as out:
        tmp = Path(out.name)
        try:
            out.write(data)
            out.flush()
            os.fchmod(out.fileno(), mode)
            os.fsync(out.fileno())
            if check:
                check()
            os.replace(tmp, path)
        finally:
            tmp.unlink(missing_ok=True)


class Source:
    def __init__(self, root, path):
        self.root, self.path = root, path
        _local(root, path)
        if not path.is_file() or path.suffix.lower() not in ('.lua', '.luau'):
            raise ProjectError("Choisis un script Lua ou Luau du projet.")
        self.data = path.read_bytes()
        if b'\x00' in self.data:
            raise ProjectError("Ce script contient des caractères binaires.")
        self.bom = codecs.BOM_UTF8 if self.data.startswith(codecs.BOM_UTF8) else b''
        self.crlf = b'\r\n' in self.data and b'\n' not in self.data.replace(b'\r\n', b'')
        self.text = self.data.decode('utf-8-sig')
        if self.crlf:
            self.text = self.text.replace('\r\n', '\n')

    def check(self):
        _local(self.root, self.path)
        if not self.path.is_file() or self.path.read_bytes() != self.data:
            raise Conflict("Script modifié ou supprimé sur le disque. Ton texte reste dans l’éditeur.")

    def encode(self, text):
        return self.bom + (text.replace('\n', '\r\n') if self.crlf else text).encode()

    def save(self, text):
        self.check()
        data = self.encode(text)
        if data != self.data:
            _write(self.path, data, self.check, stat.S_IMODE(self.path.stat().st_mode))
        self.data, self.text = data, text


class Project:
    def __init__(self, config):
        self.config = Path(config).resolve(strict=True)
        if not self.config.name.endswith('.project.json') or self.config.name.startswith('-'):
            raise ProjectError("Choisis un fichier Rojo .project.json.")
        self.root = self.config.parent
        self.output = self.root / 'build' / 'BloodStudio.rbxl'
        self.stamp = self.output.with_suffix('.rbxl.sha256')

    def scripts(self):
        config = json.loads(self.config.read_text(encoding="utf-8-sig"))
        tree = config.get('tree') if isinstance(config, dict) else None
        if not isinstance(tree, dict):
            raise ProjectError("Le projet Rojo ne contient pas d’arborescence.")
        result = set()

        def scan(node):
            if not isinstance(node, dict):
                return
            ref = node.get('$path')
            if isinstance(ref, dict):
                ref = ref.get('optional')
            if isinstance(ref, str):
                base = self.root / ref
                _local(self.root, base)
                for file in base.rglob('*') if base.is_dir() else [base]:
                    if (file.suffix.lower() in ('.lua', '.luau') and file.is_file()
                            and not file.is_symlink() and file.resolve() == file):
                        result.add(file.relative_to(self.root).as_posix())
            for key, child in node.items():
                if not key.startswith('$'):
                    scan(child)
        scan(tree)
        return sorted(result, key=str.casefold)

    def external_revision(self):
        _local(self.root, self.output)
        _local(self.root, self.stamp)
        actual = _revision(self.output)
        expected = self.stamp.read_text(encoding='ascii', errors='replace').strip() if self.stamp.is_file() else None
        return actual if actual != expected else None

    def _run(self, *args):
        try:
            proc = subprocess.run(list(args), cwd=self.root, stdin=subprocess.DEVNULL,
                                  capture_output=True, timeout=180)
        except subprocess.TimeoutExpired as e:
            raise ProjectError(f"{Path(args[0]).name} n’a pas répondu en trois minutes.") from e
        if proc.returncode:
            msg = (proc.stderr or proc.stdout).decode(errors='replace').strip()
            raise ProjectError(f"{Path(args[0]).name} a échoué. " + msg[-700:])
        return proc.stdout

    def build(self, approval=None):
        build = self.output.parent
        _local(self.root, build)
        build.mkdir(mode=0o700, exist_ok=True)
        initial = _revision(self.output)
        edited = self.external_revision()
        if edited != approval:
            raise Conflict("La copie RBXL a changé. Vérifie-la avant de reconstruire.")
        with tempfile.TemporaryDirectory(dir=build, prefix='.assemble-') as tmp:
            raw = Path(tmp) / 'raw.rbxl'
            candidate = raw
            self._run(os.environ.get('ROJO_BIN') or 'rojo', 'build', self.config.name, '-o', str(raw))
            post = os.environ.get('BLOODSTUDIO_POSTPROCESS')
            if post:
                candidate = Path(tmp) / 'candidate.rbxl'
                self._run(os.environ.get('LUNE_BIN') or 'lune', 'run', post, str(raw), str(candidate))
            _local(self.root, candidate)
            fingerprint = _revision(candidate)
            if not fingerprint or candidate.stat().st_size == 0:
                raise ProjectError("La construction n’a produit aucun fichier exploitable.")
            report = json.loads(self._run(os.environ.get('BLOODSTUDIO_BIN') or str(DEFAULT_ENGINE),
                                          '--classes', str(candidate)))
            if not isinstance(report, dict) or not all(type(report.get(x)) is int and report[x] >= 0
                                                       for x in ('classes', 'instances')):
                raise ProjectError("Le contrôle des classes n’a pas abouti.")
            if _revision(candidate) != fingerprint:
                raise Conflict("La copie a changé pendant sa validation.")
            _local(self.root, self.output)
            if _revision(self.output) != initial:
                raise Conflict("La copie a changé pendant la construction. Elle a été conservée.")
            if edited:
                suffix = datetime.now().strftime('%Y%m%d-%H%M%S-%f')
                backup = build / f"BloodStudio-{suffix}.rbxl"
                with self.output.open('rb') as original, backup.open('xb') as saved:
                    shutil.copyfileobj(original, saved)
                if _revision(backup) != edited or _revision(self.output) != edited:
                    raise Conflict("La copie a changé pendant la sauvegarde. Reconstruction annulée.")
            if initial is None:
                # A concurrent creator must not lose their newly created file.
                os.link(candidate, self.output)
            else:
                os.replace(candidate, self.output)
            _write(self.stamp, (fingerprint + '\n').encode())
            return report

    def launch(self, play=False):
        _local(self.root, self.output)
        if not self.output.is_file():
            raise ProjectError("Construis d’abord une copie du jeu.")
        exe = os.environ.get('RUSTUDIO_BIN') or 'rustudio'
        args = [exe, str(self.output)] + (['--play'] if play else [])
        return subprocess.Popen(args, cwd=self.root, start_new_session=True)


def project_window(app, project, scripts=None):
    """Import GTK only for the GUI so file and build tests also run on CI."""
    from gi.repository import Gtk, GtkSource, Gio, GLib, Pango

    class Window(Gtk.ApplicationWindow):
        def __init__(self):
            super().__init__(application=app, title=f"{project.config.stem} · BloodStudio")
            self.set_default_size(1120, 740)
            self.active_doc = None
            self.busy = False
            self.dialog = None
            self.scripts = project.scripts() if scripts is None else scripts
            bar = Gtk.HeaderBar()
            self.set_titlebar(bar)
            self.buttons = []
            for label, fn, side in (
                ('Enregistrer', self.save, 'start'),
                ('Recharger', self.reload, 'start'),
                ('Jouer', lambda: self.request_build('play'), 'end'),
                ('Ouvrir dans Rustudio', lambda: self.request_build('open'), 'end'),
                ('Construire la copie', lambda: self.request_build('build'), 'end'),
            ):
                btn = Gtk.Button(label=label)
                btn.connect("clicked", lambda _, callback=fn: callback())
                (bar.pack_start if side == 'start' else bar.pack_end)(btn)
                self.buttons.append(btn)
            self.buttons[2].add_css_class("suggested-action")
            self.buttons[2].set_tooltip_text("Reconstruire puis lancer la copie locale dans Rustudio")
            self.buttons[3].set_tooltip_text("Reconstruire puis ouvrir la copie locale dans Rustudio")
            root = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
            self.set_child(root)
            splitter = Gtk.Paned(orientation=Gtk.Orientation.HORIZONTAL, vexpand=True)
            splitter.set_position(300)
            root.append(splitter)
            side = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8, margin_top=10,
                           margin_start=10, margin_end=10)
            splitter.set_start_child(side)
            self.search = Gtk.SearchEntry(placeholder_text="Rechercher un script…")
            side.append(self.search)
            self.count = Gtk.Label(xalign=0)
            self.count.add_css_class("dim-label")
            side.append(self.count)
            self.listbox = Gtk.ListBox(selection_mode=Gtk.SelectionMode.NONE)
            self.listbox.add_css_class('navigation-sidebar')
            for name in self.scripts:
                row = Gtk.ListBoxRow()
                row.path = name
                row.set_tooltip_text(name)
                label = Gtk.Label(label=name, xalign=0, ellipsize=Pango.EllipsizeMode.START,
                                  margin_bottom=5, margin_top=5)
                row.set_child(label)
                self.listbox.append(row)
            self.filter_text = ''
            self.listbox.set_filter_func(lambda row: self.filter_text in row.path.casefold())
            self.listbox.connect('row-activated', lambda _, row: self.open_script(row.path))
            self.search.connect('search-changed', self.filter_changed)
            self.filter_changed(self.search)
            side.append(Gtk.ScrolledWindow(child=self.listbox, vexpand=True))
            self.right = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
            splitter.set_end_child(self.right)
            self.heading = Gtk.Label(xalign=0, margin_top=10, margin_bottom=10, margin_start=12,
                                     ellipsize=Pango.EllipsizeMode.START)
            self.heading.add_css_class('heading')
            self.right.append(self.heading)
            self.buffer = GtkSource.Buffer()
            self.buffer.set_language(GtkSource.LanguageManager.get_default().get_language('lua'))
            scheme = GtkSource.StyleSchemeManager.get_default().get_scheme('Adwaita-dark')
            if scheme:
                self.buffer.set_style_scheme(scheme)
            self.code = GtkSource.View(buffer=self.buffer, monospace=True, show_line_numbers=True,
                                       highlight_current_line=True, auto_indent=True, tab_width=4,
                                       left_margin=8, right_margin=10, top_margin=6)
            self.right.append(Gtk.ScrolledWindow(child=self.code, vexpand=True, hexpand=True))
            self.status = Gtk.Label(xalign=0, margin_start=14, margin_top=9, margin_end=12,
                                    margin_bottom=9, ellipsize=Pango.EllipsizeMode.END)
            root.append(Gtk.Separator())
            root.append(self.status)
            self.buffer.connect('modified-changed', lambda *_: self.sync())
            self.connect('close-request', self.close_requested)
            for name, accels, callback in (
                ('save', ['<Primary>s'], self.save),
                ('search', ['<Primary>p'], self.search.grab_focus),
                ('build', ['<Primary>b'], lambda: self.request_build('build')),
                ('play', ['F5'], lambda: self.request_build('play')),
            ):
                act = Gio.SimpleAction.new(name, None)
                act.connect('activate', lambda *_, cb=callback: cb() if not self.busy else None)
                self.add_action(act)
                app.set_accels_for_action('win.' + name, accels)
            self.sync()
            self.message("Les sources restent locales. La construction écrit build/BloodStudio.rbxl.")
            if self.scripts:
                self.load(self.scripts[0])

        def sync(self):
            dirty = self.buffer.get_modified()
            path = str(self.active_doc.path.relative_to(project.root)) if self.active_doc else "Aucun script ouvert"
            self.heading.set_text(('●  ' if dirty else '') + path)
            self.heading.set_tooltip_text(path)
            self.code.set_editable(not self.busy and self.active_doc is not None)
            self.listbox.set_sensitive(not self.busy)
            for btn in self.buttons:
                btn.set_sensitive(not self.busy)
            self.buttons[0].set_sensitive(not self.busy and dirty)
            self.buttons[1].set_sensitive(not self.busy and self.active_doc is not None)

        def message(self, msg):
            self.status.set_text(str(msg).replace('\n', '   '))
            self.status.set_tooltip_text(str(msg))

        def ask(self, title, detail, actions):
            if self.dialog is not None:
                return
            dialog = Gtk.MessageDialog(transient_for=self, modal=True, text=title,
                                       secondary_text=str(detail), buttons=Gtk.ButtonsType.NONE)
            dialog.add_button("Annuler", Gtk.ResponseType.CANCEL)
            for i, (name, action) in enumerate(actions, 1):
                dialog.add_button(name, i)
            dialog.set_default_response(Gtk.ResponseType.CANCEL)
            def answered(widget, response):
                self.dialog = None
                widget.destroy()
                if 1 <= response <= len(actions):
                    actions[response - 1][1]()
            dialog.connect('response', answered)
            self.dialog = dialog
            dialog.present()

        def filter_changed(self, widget):
            self.filter_text = widget.get_text().strip().casefold()
            self.listbox.invalidate_filter()
            n = sum(self.filter_text in name.casefold() for name in self.scripts)
            self.count.set_text(f"{n} / {len(self.scripts)} scripts du projet")

        def load(self, name):
            try:
                doc = Source(project.root, project.root / name)
            except (OSError, ValueError, ProjectError) as e:
                self.message(e)
                return
            self.active_doc = doc
            self.buffer.begin_irreversible_action()
            self.buffer.set_text(doc.text)
            self.buffer.end_irreversible_action()
            self.buffer.place_cursor(self.buffer.get_start_iter())
            self.buffer.set_modified(False)
            self.sync()
            self.code.scroll_to_iter(self.buffer.get_start_iter(), 0, False, 0, 0)
            self.message(f"{name}   ·   Ctrl+S pour enregistrer   ·   F5 pour jouer")

        def open_script(self, name):
            if self.active_doc and self.active_doc.path == project.root / name:
                return
            self.guarded(lambda: self.load(name))

        def reload(self):
            if self.active_doc:
                name = self.active_doc.path.relative_to(project.root)
                if self.buffer.get_modified():
                    self.ask("Recharger depuis le disque ?", "Ce choix abandonne tes modifications locales.",
                             [("Recharger", lambda: self.load(name))])
                else:
                    self.load(name)

        def guarded(self, fn, allow_discard=True):
            if not self.buffer.get_modified():
                fn()
                return
            options = []
            if allow_discard:
                options.append(("Abandonner", fn))
            options.append(("Enregistrer", lambda: self.save() and fn()))
            self.ask("Modifications non enregistrées", "Enregistre le script avant de continuer.", options)

        def save(self):
            if not self.active_doc or self.busy:
                return False
            if not self.buffer.get_modified():
                return True
            try:
                self.active_doc.save(self.buffer.get_text(*self.buffer.get_bounds(), True))
            except (OSError, ValueError, ProjectError) as e:
                self.message(e)
                self.ask("Enregistrement refusé", str(e) + "\nTu peux conserver ton texte dans un fichier distinct.",
                         [("Sauver le brouillon", self.save_draft)])
                return False
            self.buffer.set_modified(False)
            self.message("Script enregistré. La prochaine construction utilisera cette version.")
            return True

        def save_draft(self):
            try:
                folder = project.output.parent
                _local(project.root, folder)
                folder.mkdir(mode=0o700, exist_ok=True)
                text = self.buffer.get_text(*self.buffer.get_bounds(), True)
                with tempfile.NamedTemporaryFile(dir=folder, prefix='brouillon-', suffix='.txt',
                                                 delete=False) as file:
                    file.write(self.active_doc.encode(text))
                self.message(f"Brouillon conservé dans {file.name}. Le script d’origine est inchangé.")
            except (OSError, ProjectError) as e:
                self.message(e)

        def close_requested(self, *_):
            if self.busy:
                self.message("Construction en cours. Attends sa fin avant de fermer.")
                return True
            if self.buffer.get_modified():
                self.guarded(self.destroy)
                return True
            return False

        def request_build(self, action):
            if not self.busy:
                self.guarded(lambda: self.prepare(action), allow_discard=False)

        def prepare(self, action):
            try:
                if self.active_doc:
                    self.active_doc.check()
                edited = project.external_revision()
            except (OSError, ProjectError) as e:
                self.message(f"{e} Recharge le script ou vérifie la copie.")
                return
            if edited:
                options = []
                if action != 'build':
                    options.append(("Utiliser l’existante", lambda: self.launch(action)))
                options.append(("Archiver puis reconstruire", lambda: self.start(action, edited)))
                self.ask("La copie RBXL a été modifiée",
                         "Une reconstruction remplacera la copie par les sources Rojo. "
                         "La version actuelle sera sauvegardée sous un nom daté dans build.", options)
            else:
                self.start(action, None)

        def launch(self, action):
            try:
                project.launch(play=action == 'play')
                self.message("Ouverture de la copie locale dans Rustudio…")
            except (OSError, ProjectError) as e:
                self.message(f"Ouverture impossible. {e}")

        def start(self, action, approval):
            self.busy = True
            self.sync()
            self.message("Assemblage de la copie locale et vérification des classes…")
            def work():
                try:
                    report = project.build(approval=approval)
                except Exception as e:
                    GLib.idle_add(self.finish, action, None, str(e))
                else:
                    GLib.idle_add(self.finish, action, report, None)
            threading.Thread(target=work, daemon=True).start()

        def finish(self, action, report, error):
            self.busy = False
            self.sync()
            if error is not None:
                self.message(error)
                self.ask("Construction interrompue", error, [("Fermer", lambda: None)])
            elif action == 'build':
                self.message(f"Copie vérifiée   ·   {report['instances']} instances   ·   "
                             f"{report['classes']} classes   ·   build/BloodStudio.rbxl")
            else:
                self.launch(action)
            return GLib.SOURCE_REMOVE

    return Window()


def main(argv):
    if len(argv) != 2:
        print("Usage : project.py chemin/nom.project.json", file=sys.stderr)
        return 2
    try:
        project = Project(argv[1])
        scripts = project.scripts()
    except (OSError, ValueError, ProjectError) as e:
        print(f"Impossible d’ouvrir ce projet Rojo. {e}", file=sys.stderr)
        return 2
    import gi
    gi.require_version('Gtk', '4.0')
    gi.require_version('GtkSource', '5')
    gi.require_version('Gdk', '4.0')
    from gi.repository import Gtk, Gio, Gdk
    app = Gtk.Application(application_id='org.bloodstudio.Project', flags=Gio.ApplicationFlags.NON_UNIQUE)
    def activate(application):
        css = Gtk.CssProvider()
        css.load_from_data(b'''
            window, headerbar {background:#102632; color:#e4ecf7;}
            headerbar {border-bottom:1px solid #33515d;}
            headerbar button, searchentry {background:#1b3444; color:#e4ecf7; border:1px solid #355465; box-shadow:none;}
            headerbar button:hover {background:#245568;}
            headerbar button.suggested-action {background:#95e0d4; color:#092536; font-weight:bold;}
            headerbar button:disabled {color:#7b94a1;}
            list {background:#102632; color:#e4ecf7;}
            row:hover, row:focus {background:#1f4252;}
            separator {background:#33515d;}
            .heading {color:#9fe0d4;}
        ''')
        Gtk.StyleContext.add_provider_for_display(Gdk.Display.get_default(), css, 600)
        project_window(application, project, scripts).present()
    app.connect('activate', activate)
    return app.run([argv[0]])


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
