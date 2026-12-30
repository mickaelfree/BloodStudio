#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the native GTK interaction trace on a display or with a test compositor."""
import argparse
import os
import json
import hashlib
from pathlib import Path
import tempfile
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def reference_play(place, rustudio):
    """Run only the built-in synthetic script in a disposable, offline Rustudio."""
    from xml.etree import ElementTree as ET
    source = ET.parse(place).findall(".//ProtectedString[@name='Source']")
    if len(source) != 1 or hashlib.sha256(source[0].text.encode()).hexdigest() != (
            "593884e4a1f894243f5d282110dfbec5bf9adf10a75f30dc64605addd395f48c"):
        raise ValueError("Unexpected test script, refusing reference Play")
    with tempfile.TemporaryDirectory(prefix="bloodstudio-play-") as directory:
        root = Path(directory)
        env = dict(os.environ, HOME=directory, RUSTUDIO_OFFLINE="1",
                   RUSTUDIO_DETERMINISTIC="1", RUSTUDIO_NO_AUTO_TELEMETRY="1")
        for kind in ("CONFIG", "CACHE", "DATA", "STATE"):
            folder = root / kind.lower()
            folder.mkdir()
            env[f"XDG_{kind}_HOME"] = str(folder)
        (root / "trace.rbxlx").write_bytes(place.read_bytes())
        (root / "proof.luau").write_text(
            'local p = workspace.TestPart\nlocal c = p.Color\n'
            'game:GetService("StudioTestService"):EndTest({p.Position.Y, p.Size.X, p.Size.Z, '
            'math.round(p.CFrame.LookVector.X), math.round(c.R*255), math.round(c.G*255), '
            'math.round(c.B*255)})\n', encoding="utf-8")
        subprocess.run([rustudio, "trace.rbxlx", "--no-render", "--no-ui", "--no-plugins",
                        "--no-addons", "--play", "--fixed-dt", "1/60", "--luau", "server",
                        "proof.luau@0.5", "--seconds", "2", "--result", "proof.json",
                        "--fail-on-error"], cwd=root, env=env, timeout=60, check=True)
        proof = json.loads((root / "proof.json").read_text())
        if (proof["ended"] != "EndTest" or proof["errors"] != 0
                or proof["end_test_value"] != [7, 4, 2, -1, 240, 86, 91]):
            raise AssertionError("Unexpected Rustudio Play state")
        print("Rustudio Play confirmed position, local size, orientation and RGB")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--display-wrapper", type=Path)
    parser.add_argument("--rustudio", type=Path)
    parser.add_argument("--keep", type=Path, help="parent for a new private capture folder")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="bloodstudio-gtk-") as home:
        target = (args.keep or Path(home)).resolve(strict=True)
        env = dict(os.environ, HOME=home, GSK_RENDERER="cairo", GTK_A11Y="none",
                   GTK_THEME="Adwaita:dark", GSETTINGS_BACKEND="memory")
        for key in ("CONFIG", "DATA", "CACHE", "STATE"):
            env["XDG_" + key + "_HOME"] = str(Path(home) / key.lower())
        command = []
        if args.display_wrapper:
            command.append(args.display_wrapper.resolve(strict=True))
            env["XDG_RUNTIME_DIR"] = home
        command.extend([ROOT / "build/BloodStudio", "--self-test", target])
        run = subprocess.run(command, cwd=home, timeout=30, check=True, text=True,
                             env=env, stdout=subprocess.PIPE)
        prefix = "BloodStudio test: "
        capture, = [Path(line[len(prefix):]) for line in run.stdout.splitlines()
                    if line.startswith(prefix)]
        if capture.resolve().parent != target:
            raise RuntimeError("Unexpected capture directory")
        for name in ("editor.png", "script.png", "play.png", "account.png"):
            with (capture / name).open("rb") as f:
                if f.read(8) != b"\x89PNG\r\n\x1a\n":
                    raise RuntimeError("Missing GTK capture")
        from xml.etree import ElementTree as ET
        objects = ET.parse(capture / "objects.rbxlx")
        workspace = objects.find("./Item[@class='Workspace']")
        spawn, = workspace.findall("Item[@class='SpawnLocation']")
        seat, = workspace.findall("Item[@class='Seat']")
        source, = objects.findall(".//ProtectedString[@name='Source']")
        if (source.text != (ROOT / "studio/native/character.luau").read_text()
                or spawn.findtext("Properties/string[@name='Name']") != "Start"
                or float(seat.findtext("Properties/CoordinateFrame[@name='CFrame']/X")) != 6):
            raise RuntimeError("The typed export changed the NPC script, spawn or seat")
        for name in ("photo.png", "photo-panel.png"):
            data = (capture / name).read_bytes()
            if not data.startswith(b"\x89PNG\r\n\x1a\n") or not data.endswith(b"IEND\xaeB`\x82"):
                raise RuntimeError(f"Missing Blood Photo capture {name}")
            if name == "photo.png" and data[16:24] != bytes.fromhex("0000078000000438"):
                raise RuntimeError("Incorrect thumbnail dimensions")
        print("Native editor trace passed")
        if args.keep:
            print(capture)
        if args.rustudio:
            subprocess.run([sys.executable, ROOT / "studio/import_scene/verify_document.py",
                            capture / "edited.rbxlx", "--rustudio", args.rustudio.resolve()],
                           check=True)
            subprocess.run([sys.executable, ROOT / "studio/import_scene/verify_document.py",
                            capture / "objects.rbxlx", "--rustudio", args.rustudio.resolve()],
                           check=True)
            reference_play(capture / "edited.rbxlx", args.rustudio.resolve())


if __name__ == "__main__":
    main()
