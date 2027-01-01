#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the Linux editor without changing the portable Blood workspace."""
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
MODULES = ("gtk4 >= 4.10", "gtksourceview-5", "libcurl >= 7.85", "jansson >= 2.10", "libsoup-3.0 >= 3.2")


def flags(option, prefix, modules=MODULES):
    raw = subprocess.check_output(["pkg-config", option, *modules], text=True)
    words = shlex.split(raw)
    if not words or not all(word.startswith(prefix) for word in words):
        raise SystemExit(f"Unexpected pkg-config {option} output")
    return json.dumps([word.removeprefix("-l") for word in words])


def has_opengl():
    """The full picture is a program of its own. Without the files of OpenGL the
    editor is built all the same, and draws boxes."""
    return subprocess.run(["pkg-config", "--exists", "epoxy", "egl"]).returncode == 0


def together(commands, workspace):
    """Run independent commands at the same time and stop at the first failure."""
    running = [subprocess.Popen(["blood", *c], cwd=workspace, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
               for c in commands]
    failed = None
    for command, process in zip(commands, running):
        said = process.communicate()[0]
        print(said, end="", flush=True)
        if process.returncode and not failed:
            failed = subprocess.CalledProcessError(process.returncode, ["blood", *command])
    if failed:
        raise failed


def prepare(workspace):
    source = ROOT / "studio"
    if source.is_symlink():
        raise SystemExit("Expected a regular studio source directory")
    for directory, dirs, names in os.walk(source, followlinks=False):
        root = Path(directory)
        dirs[:] = [d for d in dirs if not d.startswith(".") and d != "__pycache__"]
        dest = workspace / root.relative_to(source)
        dest.mkdir(exist_ok=True)
        for name in names:
            path = root / name
            if not name.startswith(".") and not path.is_symlink() and path.is_file():
                shutil.copyfile(path, dest / name)

    # Embed the local, auditable API shim into the Blood executable.
    shim = (workspace / "native/workspace.luau").read_text(encoding="utf-8")
    npc = (workspace / "native/character.luau").read_text(encoding="utf-8")
    (workspace / "native/bindings.blood").write_text(
        "namespace native_editor\npriv const WORKSPACE: str = " + json.dumps(shim, ensure_ascii=False) + "\n"
        "priv const NPC_SOURCE: str = " + json.dumps(npc, ensure_ascii=False) + "\n",
        encoding="utf-8")
    config = workspace / "workspace.blood"
    content, count = re.subn(r"(\bmembers\s*:\s*\[)", r'\1"native", ', config.read_text())
    if count != 1:
        raise SystemExit("Expected one members array in studio/workspace.blood")
    config.write_text(content)
    template = (workspace / "native/package.blood.in").read_text()
    generated = template.replace("@INCLUDES@", flags("--cflags-only-I", "-I"))
    generated = generated.replace("@LIBS@", flags("--libs-only-l", "-l"))
    (workspace / "native/package.blood").write_text(generated)
    view = workspace / "view/package.blood"
    content, count = re.subn(r"c_flags: \[.*?\]", lambda _: "c_flags: " + flags("--cflags-only-I", "-I", ("pangocairo",)), view.read_text(), flags=re.S)
    if count != 1:
        raise SystemExit("Expected one c_flags array in studio/view/package.blood")
    view.write_text(content)


def main():
    BUILD.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="native-workspace-") as private:
        workspace = Path(private)
        prepare(workspace)
        binary = workspace / "BloodStudio"
        view = workspace / "bloodstudio-view"
        opengl = has_opengl()
        subprocess.run(["blood", "check"], cwd=workspace, check=True)
        together([["lint"],
                  ["test", "native_editor", "--engine", "native", "--release"],
                  ["build", "--release", "native_editor.main", "--opt", "3", "-o", str(binary)],
                  *([["test", "view", "--engine", "native", "--release"],
                     ["build", "--release", "view.main", "--opt", "3", "-o", str(view)]] if opengl else [])], workspace)
        for program in (binary, *((view,) if opengl else ())):
            if os.fsencode(ROOT) in program.read_bytes():
                raise SystemExit("Refusing to publish an executable containing the local source path")
        binary.replace(BUILD / "BloodStudio")
        if opengl:
            view.replace(BUILD / "bloodstudio-view")
        else:
            # An older one would not follow the same orders.
            (BUILD / "bloodstudio-view").unlink(missing_ok=True)
            print("No bloodstudio-view: install libepoxy-dev and libegl-dev for the full picture")


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
