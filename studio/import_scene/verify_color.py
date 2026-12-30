#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Round-trip a synthetic RGB fixture, then read the result in Rustudio Play."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--rustudio", required=True, type=Path)
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    rustudio = args.rustudio.resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="bloodstudio-color-") as directory:
        root = Path(directory)
        env = dict(os.environ, HOME=directory, RUSTUDIO_OFFLINE="1",
                   RUSTUDIO_DETERMINISTIC="1", RUSTUDIO_NO_AUTO_TELEMETRY="1")
        for kind in ("CONFIG", "CACHE", "DATA", "STATE"):
            path = root / kind.lower()
            path.mkdir()
            env[f"XDG_{kind}_HOME"] = str(path)

        def blood(*options, commands):
            return subprocess.run([binary, *options, "-"], input=commands, cwd=root,
                                  env=env, check=True, timeout=15, stdout=subprocess.PIPE).stdout

        # Use the packed 0xFFRRGGBB convention in rustudio's checks/ui-blur.
        # The scene CLI intentionally has no color command.
        xml = blood("--export", commands=b"add Blue 0 -1 0 64 2 64\n")
        tag = b'        <Color3uint8 name="Color3uint8">4279069100</Color3uint8>\n'
        anchor = b'        <Vector3 name="size">'
        if xml.count(anchor) != 1:
            raise AssertionError("Expected a single uncolored Part")
        base = root / "input.rbxlx"
        base.write_bytes(xml.replace(anchor, tag + anchor))
        edited = blood("--edit", base, commands=b"select 1\nmove 1 0 0\n")
        if edited.count(tag) != 1 or edited == base.read_bytes():
            raise AssertionError("Expected a translated Part with the same RGB value")
        place = root / "edited.rbxlx"
        place.write_bytes(edited)
        script = root / "inspect.luau"
        script.write_text(
            'local part = workspace.Blue\n'
            'assert(part.Position.X == 1)\n'
            'local c = part.Color\n'
            'local rgb = { math.round(c.R * 255), math.round(c.G * 255), math.round(c.B * 255) }\n'
            'game:GetService("StudioTestService"):EndTest(rgb)\n', encoding="utf-8")
        result = root / "result.json"
        subprocess.run([rustudio, place, "--no-render", "--no-ui", "--no-plugins", "--no-addons",
                        "--play", "--fixed-dt", "1/60", "--luau", "server", "inspect.luau@0.5",
                        "--seconds", "2", "--result", result, "--fail-on-error"],
                       cwd=root, env=env, timeout=60, check=True)
        proof = json.loads(result.read_text(encoding="utf-8"))
        if (proof["ended"] != "EndTest" or proof["errors"] != 0
                or proof["end_test_value"] != [13, 105, 172]):
            raise AssertionError("Rustudio did not confirm the translated blue Part")
        print(f"Rustudio Play confirmed X=1 and RGB(13, 105, 172), {proof['warnings']} warnings")


if __name__ == "__main__":
    main()
