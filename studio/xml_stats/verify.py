#!/usr/bin/env python3
"""Exercise the native reader against Python's independent XML parser on generated files."""
# SPDX-License-Identifier: GPL-3.0-only
from __future__ import annotations

import collections
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET


def expected(data: bytes) -> dict:
    root = ET.fromstring(data)
    counts = collections.Counter()
    max_depth = 0
    pending = [(root, 0)]
    while pending:
        node, depth = pending.pop()
        if node.tag == "Item":
            counts[node.attrib["class"]] += 1
            depth += 1
            max_depth = max(max_depth, depth)
        pending.extend((child, depth) for child in node)
    return dict(instances=sum(counts.values()), max_depth=max_depth, classes=dict(counts))


def valid_inputs():
    for path in sorted(Path(__file__).with_name("fixtures").glob("*.rbx*x")):
        yield path.name, path.read_bytes()
    yield "bom.rbxlx", b"\xef\xbb\xbf<?xml version='1.0'?><roblox><Item class='Part'/></roblox>"
    yield "empty.rbxmx", b"<roblox version='4'/>"
    yield "split.rbxlx", (
        b"<roblox><Item class='Script'><Properties><ProtectedString name='Source'><![CDATA["
        + (b"<Item class='Ignored'/>" * 8000)
        + b"]]></ProtectedString></Properties><Item class='Part'/></Item></roblox>"
    )
    rng = random.Random(7331)
    for count in (1, 8, 63, 512, 16_384):
        root = ET.Element("roblox", version="4")
        nodes = [root]
        for i in range(count):
            kind = rng.choice(("Folder", "Part", "Seat", "Script", "Model", "Workspace"))
            node = ET.SubElement(rng.choice(nodes), "Item", {"class": kind, "referent": f"RBX{i}"})
            props = ET.SubElement(node, "Properties")
            ET.SubElement(props, "string", name="Name").text = "a > b & c < d"
            nodes.append(node)
        yield f"random-{count}.rbxlx", ET.tostring(root, encoding="utf-8", xml_declaration=True)


def check(program: Path) -> None:
    def run(*args):
        return subprocess.run([program, "--stats", *args], capture_output=True, timeout=30)

    def rejected(code, *args):
        p = run(*args)
        if p.returncode != code or p.stdout or not p.stderr.startswith((b"xml_stats:", b"usage:")):
            raise RuntimeError(f"expected exit {code}, empty stdout and diagnostic for {args}, got {p!r}")

    with tempfile.TemporaryDirectory() as scratch:
        root = Path(scratch)
        valid_count = bad_count = 0
        for name, data in valid_inputs():
            path = root / name
            path.write_bytes(data)
            p = run(path)
            stats = expected(data)
            output = json.dumps(stats, separators=(",", ":"), ensure_ascii=False)
            if p.returncode or p.stderr or json.loads(p.stdout) != stats:
                raise RuntimeError(f"{name} divergence from {output}: {p!r}")
            keys = list(json.loads(p.stdout)["classes"])
            if keys != sorted(keys) or p.stdout.count(b"\n") != 1 or not p.stdout.endswith(b"\n"):
                raise RuntimeError(f"{name} lacks the sorted compact JSON format")
            valid_count += 1
        path = root / "bad.rbxlx"
        for bad in (
            b"no XML",
            b"<roblox>\xff</roblox>",
            b"<roblox><Item class='Part'></roblox>",
            b"<roblox><Item/></roblox>",
            b"<!DOCTYPE roblox><roblox/>",
            b"<roblox>" + b"<a>" * 4096 + b"</a>" * 4096 + b"</roblox>",
            b"<roblox><Item class='" + b"A" * 257 + b"'/></roblox>",
            b"<roblox><Item class='Part'/></roblox><roblox/>",
        ):
            path.write_bytes(bad)
            rejected(1, path)
            bad_count += 1
        rejected(1, root / "missing.rbxlx")
        rejected(2)
        rejected(2, path, path)
        print(f"XML parity passed for {valid_count} files and {bad_count + 3} invalid invocations")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 verify.py /path/to/bloodstudio")
    check(Path(sys.argv[1]).resolve())
