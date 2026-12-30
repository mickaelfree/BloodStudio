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


def flags(option, prefix):
    raw = subprocess.check_output(["pkg-config", option, *MODULES], text=True)
    words = shlex.split(raw)
    if not words or not all(word.startswith(prefix) for word in words):
        raise SystemExit(f"Unexpected pkg-config {option} output")
    return json.dumps([word.removeprefix("-l") for word in words])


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


def main():
    BUILD.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="native-workspace-") as private:
        workspace = Path(private)
        prepare(workspace)
        binary = workspace / "BloodStudio"
        for args in (["check"], ["lint"], ["test", "native_editor", "--engine", "native", "--release"],
                     ["build", "--release", "native_editor.main", "--opt", "3", "-o", str(binary)]):
            subprocess.run(["blood", *args], cwd=workspace, check=True)
        if os.fsencode(ROOT) in binary.read_bytes():
            raise SystemExit("Refusing to publish an executable containing the local source path")
        binary.replace(BUILD / "BloodStudio")


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
