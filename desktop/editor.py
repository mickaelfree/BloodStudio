# SPDX-License-Identifier: GPL-3.0-only
"""Document operations delegated to BloodStudio. This module has no GUI dependency."""
from __future__ import annotations

import json
import math
import os
from dataclasses import dataclass
from pathlib import Path
import shutil
import stat
import subprocess
import tempfile
import xml.etree.ElementTree as ET

HERE = Path(__file__).resolve().parent
LIMIT = 8 * 1024 * 1024
FORMATS = {".scene", ".rbxlx", ".rbxmx", ".rbxl", ".rbxm"}


class EditorError(Exception):
    pass


def executable():
    return os.environ.get("BLOODSTUDIO_BIN") or str(HERE.parent / "build" / "bloodstudio")


def run(*args, source=""):
    try:
        proc = subprocess.run([executable(), *args], input=source.encode(), timeout=20,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except FileNotFoundError as e:
        raise EditorError("Le moteur BloodStudio est introuvable. Vérifie son installation.") from e
    except subprocess.TimeoutExpired as e:
        raise EditorError("Le moteur n’a pas répondu dans les 20 secondes.") from e
    if proc.returncode:
        reason = proc.stderr.decode(errors="replace").strip()[:400]
        raise EditorError(reason or f"Erreur du moteur BloodStudio ({proc.returncode}).")
    return proc.stdout


def number(value):
    value = float(value)
    if not math.isfinite(value):
        raise EditorError("Saisis un nombre fini.")
    return format(value, ".9g")


def components(vector):
    return " ".join(map(number, vector))


@dataclass(frozen=True)
class Part:
    id: int
    name: str
    position: tuple
    size: tuple
    kind: str = "Part"

    def add(self):
        if not self.name or any(c.isspace() for c in self.name):
            raise EditorError("Les noms de blocs doivent tenir en un seul mot.")
        command = {"Part": "add", "Seat": "seat", "SpawnLocation": "spawn"}.get(self.kind)
        if not command:
            raise EditorError("Type d’objet inconnu.")
        return f"{command} {self.name} {components(self.position)} {components(self.size)}"


def parts_in(xml):
    # Parse only the strict canonical export returned by the trusted Blood CLI.
    def vector(parent):
        return tuple(float(parent.findtext(axis)) for axis in "XYZ")

    result = {}
    for item in ET.fromstring(xml).findall("./Item/Item"):
        props = item.find("Properties")
        key = int(item.get("referent")[3:])
        result[key] = Part(key, props.findtext("string"), vector(props.find("CoordinateFrame")),
                           vector(props.find("Vector3")), item.get("class"))
    return result


def reconstruct(xml):
    """Represent an export as a standalone command log, retaining sparse IDs."""
    log, previous = [], 0
    for part in parts_in(xml).values():
        for _ in range(previous + 1, part.id):
            log.extend(("add Réservé 0 0 0 1 1 1", "delete"))
        log.append(part.add())
        previous = part.id
    return "".join(line + "\n" for line in log)


def write_new(path, data):
    """No truncation of existing files, including symlinks."""
    with path.open("xb") as stream:
        stream.write(data)


class Document:
    def __init__(self):
        self.origin = self.saved_file = self.saved_data = None
        self.title = "Sans titre"
        self.report = None
        self.log = self.saved_log = ""
        self.xml = b""
        self.parts = {}
        self.selected = None
        self.undo_stack, self.redo_stack = [], []

    @property
    def dirty(self):
        return self.log != self.saved_log

    @property
    def readonly(self):
        return self.report is not None

    @property
    def active(self):
        return self.parts.get(self.selected)

    @classmethod
    def create(cls, source="", title="Sans titre"):
        doc = cls()
        doc.title = title
        doc._render(source)
        doc.saved_log = source
        doc.selected = next(iter(doc.parts), None)
        return doc

    @classmethod
    def open(cls, path):
        path = Path(path).absolute()
        ext = path.suffix.lower()
        if ext not in FORMATS or not stat.S_ISREG(path.stat().st_mode):
            raise EditorError("Choisis un fichier .scene, .rbxlx, .rbxmx, .rbxl ou .rbxm.")
        if ext == ".scene":
            if path.stat().st_size > LIMIT:
                raise EditorError("Le fichier .scene dépasse 8 Mio.")
            doc = cls.create(path.read_text(encoding="utf-8-sig"))
        elif ext in (".rbxl", ".rbxm"):
            doc = cls()
            doc.report = json.loads(run("--classes", path))
        else:
            doc = cls()
            if ext == ".rbxlx":
                try:
                    xml = run("--edit", path, "-")
                    candidate = cls.create(reconstruct(xml))
                    if candidate.xml != xml:
                        raise EditorError("Réexport non identique.")
                    doc = candidate
                except EditorError:
                    doc.report = json.loads(run("--stats", path))
            else:
                doc.report = json.loads(run("--stats", path))
        doc.title = path.name
        doc.origin = path
        return doc

    def _render(self, source):
        if self.readonly:
            raise EditorError("Ce fichier est ouvert en lecture seule.")
        if len(source.encode()) > LIMIT:
            raise EditorError("Le journal de la scène dépasse 8 Mio.")
        xml = run("--export", "-", source=source)
        parts = parts_in(xml)
        if len(xml) > LIMIT or max(parts, default=0) > 8192:
            raise EditorError("La scène dépasse les limites de réouverture de BloodStudio.")
        self.log, self.xml, self.parts = source, xml, parts

    def _append(self, command):
        source = self.log + ("" if self.log.endswith("\n") or not self.log else "\n")
        self._render(source + command + "\n")

    def change(self, command):
        previous, before, previous_log = self.selected, self.xml, self.log
        inserting = command.startswith(("add ", "spawn ", "seat "))
        if not inserting:
            if not self.active:
                raise EditorError("Sélectionne un bloc dans la scène.")
            command = f"select {previous}\n{command}"
        self._append(command)
        if before == self.xml:
            self.log = previous_log
            return
        if inserting:
            self.selected = max(self.parts)
        if self.selected not in self.parts:
            self.selected = next(iter(self.parts), None)
        self.undo_stack.append((previous, self.selected))
        self.redo_stack.clear()

    def undo(self, reverse=False):
        source, target = (self.redo_stack, self.undo_stack) if reverse else (self.undo_stack, self.redo_stack)
        if source and not self.readonly:
            self._append("redo" if reverse else "undo")
            pair = source.pop()
            self.selected = pair[int(reverse)]
            target.append(pair)

    def translate(self, delta):
        if any(delta):
            self.change("move " + components(delta))

    def apply(self, target, resize):
        if not self.active:
            raise EditorError("Sélectionne un bloc.")
        if resize:
            if min(target) <= 0:
                raise EditorError("Les dimensions doivent être strictement positives.")
            ratios = tuple(a / b for a, b in zip(target, self.active.size))
            if ratios != (1, 1, 1):
                self.change("scale " + components(ratios))
        else:
            self.translate(tuple(a - b for a, b in zip(target, self.active.position)))

    def save(self, path=None, export=False):
        if self.readonly:
            raise EditorError("Lecture seule.")
        suffix = ".rbxlx" if export else ".scene"
        path = Path(path or self.saved_file).absolute()
        if path.suffix.lower() != suffix:
            raise EditorError(f"Nom de fichier attendu avec l’extension {suffix}.")
        data = self.xml if export else self.log.encode()
        if path == self.saved_file and not export:
            if path.is_symlink() or path.stat().st_size != len(self.saved_data) or path.read_bytes() != self.saved_data:
                raise EditorError("Le fichier a changé sur le disque. Enregistre une nouvelle copie.")
            with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as handle:
                tmp = Path(handle.name)
                try:
                    handle.write(data)
                    handle.flush()
                    os.fsync(handle.fileno())
                    os.replace(tmp, path)
                finally:
                    tmp.unlink(missing_ok=True)
        else:
            try:
                write_new(path, data)
            except FileExistsError as e:
                raise EditorError("Ce fichier existe déjà. Choisis un nouveau nom pour préserver l’original.") from e
        if not export:
            self.title, self.saved_file = path.name, path
            self.saved_log, self.saved_data = self.log, data

    def rustudio_copy(self):
        exe = os.environ.get("RUSTUDIO_BIN") or shutil.which("rustudio")
        if not exe:
            raise EditorError("Rustudio est introuvable. Vérifie son installation.")
        base = Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache") / "bloodstudio"
        base.mkdir(mode=0o700, parents=True, exist_ok=True)
        folder = Path(tempfile.mkdtemp(prefix="copie-", dir=base))
        if self.readonly:
            target = folder / self.origin.name
            shutil.copyfile(self.origin, target)
        else:
            target = folder / (Path(self.title).stem + ".rbxlx")
            write_new(target, self.xml)
        subprocess.Popen([exe, str(target)], start_new_session=True)
        return target
