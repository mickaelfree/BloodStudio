#!/usr/bin/env python3
"""Exercise the scene CLI and optionally import both files in Rustudio."""
# SPDX-License-Identifier: GPL-3.0-only
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parent
CASES = {
    "platform": [
        ("RBX1", "Floor", (0, -0.5, 0), (24, 1, 24)),
        ("RBX2", "Step", (2, 1, 0), (4, 2, 4)),
        ("RBX3", "Top", (6, 2, 0), (4, 1, 4)),
    ],
    "sparse": [
        ("RBX1", "A&B", (0, 0, 0), (1, 2, 3)),
        ("RBX3", "<Tower>", (8, 5, -0.125), (4, 10, 4)),
    ],
}


def require(ok, message):
    if not ok:
        raise AssertionError(message)


def axes(element):
    return tuple(float(element.findtext(k)) for k in "XYZ")


def inspect(data, expected):
    document = ET.fromstring(data)
    require(document.tag == "roblox" and document.get("version") == "4", "wrong schema")
    workspace, = document.findall("Item")
    require(workspace.get("class") == "Workspace", "wrong root")
    records = []
    for item in workspace.findall("Item"):
        require(item.get("class") == "Part", "non-part child")
        props = item.find("Properties")
        frame = props.find("CoordinateFrame[@name='CFrame']")
        for i in range(3):
            for j in range(3):
                require(float(frame.findtext(f"R{i}{j}")) == (i == j), "wrong rotation")
        require(props.findtext("bool[@name='Anchored']") == "true", "unanchored part")
        records.append((item.get("referent"), props.findtext("string[@name='Name']"),
                        axes(frame), axes(props.find("Vector3[@name='size']"))))
    require(records == expected, f"scene mismatch {records!r}")


def run_scene(executable, source, directory):
    script = ROOT / "examples" / f"{source}.scene"
    file_result = subprocess.run([executable, "--export", script], cwd=directory, check=True,
                                 capture_output=True, timeout=15).stdout
    piped = subprocess.run([executable, "--export", "-"], cwd=directory, input=script.read_bytes(),
                           check=True, capture_output=True, timeout=15).stdout
    require(file_result == piped, "file and stdin disagree")
    return file_result


def rustudio_check(rustudio, place, count, home):
    env = dict(os.environ, HOME=str(home), RUSTUDIO_DETERMINISTIC="1")
    for kind in ("CONFIG", "CACHE", "DATA", "STATE"):
        path = home / kind.lower()
        path.mkdir(exist_ok=True)
        env[f"XDG_{kind}_HOME"] = str(path)
    proc = subprocess.run([rustudio, "--stats", place], check=True, env=env, cwd=home,
                          capture_output=True, text=True, timeout=60)
    # The summary line can include Terrain. Match the exact class counts.
    output = proc.stdout + proc.stderr
    for name, n in [("Workspace", 1), ("Part", count)]:
        require(re.search(rf"(?m)^[ \t]*{n}[ \t]+{name}[ \t]*$", output),
                f"{place.name} missing {n} {name}\n{output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--rustudio", type=Path, help="path to the upstream executable")
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="scene-verify-") as directory:
        home = Path(directory)
        for name, expected in CASES.items():
            xml = run_scene(binary, name, home)
            inspect(xml, expected)
            print(f"{name} passed file, stdin and geometry checks")
            if args.rustudio:
                place = home / f"{name}.rbxlx"
                place.write_bytes(xml)
                rustudio_check(args.rustudio.resolve(strict=True), place, len(expected), home)
                print(f"{name} passed Rustudio import with {len(expected)} Part objects")
        bad = subprocess.run([binary, "--export", "-"], input=b"add A 0 0 0 1 1 1\nscale 1 0 2\n",
                             capture_output=True, timeout=15, cwd=home)
        require(bad.returncode == 2 and not bad.stdout and b"line 2" in bad.stderr,
                "invalid input emitted partial XML or failed to identify the line")
        print("Invalid script rejected without partial output")


if __name__ == "__main__":
    main()
