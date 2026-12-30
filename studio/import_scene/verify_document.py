#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Verify a native editor sample in Rustudio without running its game scripts."""

import argparse
from collections import Counter
import os
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET


def expected(data):
    if b"<!DOCTYPE" in data:
        raise ValueError("A BloodStudio export must not declare a document type")
    root = ET.fromstring(data)
    if root.tag != "roblox" or root.get("version") != "4":
        raise ValueError("Expected a version 4 Roblox XML export")
    workspace, = root.findall("Item[@class='Workspace']")
    service, = root.findall("Item[@class='ServerScriptService']")
    script, = service.findall("Item[@class='Script']")
    name, = script.findall("Properties/string[@name='Name']")
    source, = script.findall("Properties/ProtectedString[@name='Source']")
    if name.text != "Main" or not source.text:
        raise ValueError("Expected a nonempty ServerScriptService.Main script")
    types = ("Part", "Seat", "SpawnLocation")
    direct = Counter(item.get("class") for item in workspace.findall("Item"))
    for item in workspace.findall("Item"):
        kind = item.get("class")
        required = {"Anchored": "true"}
        if kind == "SpawnLocation":
            required.update(Enabled="true", Neutral="true")
        elif kind == "Seat":
            required.update(Disabled="false")
        properties = item.findall("Properties/bool")
        if (len(properties) != len(required)
                or {p.get("name"): p.text for p in properties} != required):
            raise ValueError(f"Unexpected {kind} flags")
    classes = Counter(item.get("class") for item in root.iter("Item"))
    target = {"Workspace": 1, "ServerScriptService": 1, "Script": 1}
    target.update({kind: direct[kind] for kind in types if direct[kind] or kind == "Part"})
    if classes != Counter(target):
        raise ValueError("Unexpected classes or hierarchy in native editor export")
    return target, source.text.encode("utf-8")


def verify(path, rustudio):
    with path.open("rb") as f:
        data = f.read(8 * 1024 * 1024 + 1)
    if len(data) > 8 * 1024 * 1024:
        raise ValueError("Expected at most 8 MiB of XML")
    counts, source = expected(data)
    with tempfile.TemporaryDirectory(prefix="bloodstudio-document-") as directory:
        root = Path(directory)
        env = dict(os.environ, HOME=directory, RUSTUDIO_OFFLINE="1",
                   RUSTUDIO_DETERMINISTIC="1", RUSTUDIO_NO_AUTO_TELEMETRY="1")
        for kind in ("CONFIG", "CACHE", "DATA", "STATE"):
            folder = root / kind.lower()
            folder.mkdir()
            env[f"XDG_{kind}_HOME"] = str(folder)
        place = root / "sample.rbxlx"
        place.write_bytes(data)

        def run(*options):
            result = subprocess.run([rustudio, *options], cwd=root, env=env, check=True,
                                    timeout=60, capture_output=True, text=True)
            return result.stdout + "\n" + result.stderr

        stats = run("--stats", place)
        # Match class rows, excluding the summary that includes Terrain.
        for kind, count in counts.items():
            rows = re.findall(rf"(?m)^[ \t]*(\d+)[ \t]+{kind}[ \t]*$", stats)
            if [int(n) for n in rows] != ([count] if count else []):
                raise AssertionError(f"Rustudio did not confirm {count} {kind}")
        dump = root / "dump"
        run("--dump-scripts", place, dump)
        output = dump / "ServerScriptService.Main.luau"
        if not output.is_file() or output.read_bytes() != source:
            raise AssertionError("Rustudio script bytes differ from the editor export")
        print(f"Rustudio confirmed {counts} and "
              f"{len(source)} identical bytes in ServerScriptService.Main")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("place", type=Path)
    parser.add_argument("--rustudio", type=Path, required=True)
    args = parser.parse_args()
    verify(args.place, args.rustudio.resolve(strict=True))


if __name__ == "__main__":
    main()
