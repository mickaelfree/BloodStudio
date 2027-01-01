# SPDX-License-Identifier: GPL-3.0-only
"""Scriptless constraints with interleaved Ref columns in reverse Explorer order."""
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

from test_binary_attachments import (OPAQUE, ROOT, chunk, compare_rustudio_frames, expected,
                                     reference_frames, refs, string, u32, vectors)
from check_hierarchy import ATTACHMENT_HOSTS, build

FAULTS = [(i, fault) for i in range(2) for fault in ("empty", "wrong", "short", "long", "duplicate")]


def link_fixture(kind="RopeConstraint", *, pair=(0, 9), fault=None, place=False):
    """The first visible rope points forward to id zero and a second Part's Attachment."""
    groups = [
        ("Model", [12], ["Rig"]),
        (kind, [36, 27], ["Loose", "Cable"]),
        ("Part", [24, 19], ["Right", "Left"]),
        ("Attachment", [9, 0], ["B", "A"]),
    ]
    order = [12, 27, 19, 0, 24, 9, 36]
    parents = [-1, 12, 12, 19, 12, 24, 12]
    if place:
        groups.append(("Workspace", [1], ["Workspace"]))
        order.insert(0, 1)
        parents[:1] = [-1, 1]
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, len(groups), len(order), 0)]
    for key, (cls, ids, _) in enumerate(groups):
        service = cls == "Workspace"
        body = u32(key) + string(cls) + bytes([service]) + u32(len(ids)) + refs(ids)
        blocks.append(chunk(b"INST", body + (b"\x01" if service else b"")))

    def prop(key, name, value):
        blocks.append(chunk(b"PROP", u32(key) + string(name) + value))

    for key, (_, _, names) in enumerate(groups):
        prop(key, "Name", b"\x01" + b"".join(map(string, names)))
    for i, (other, target) in enumerate(zip((9, -1), pair, strict=True)):
        if target is None:
            continue
        name = f"Attachment{i}"
        raw = b"\x13" + refs([other, target])
        variants = {"empty": b"", "wrong": b"\x12" + raw[1:], "short": raw[:-1], "long": raw + b"\0"}
        error = fault[1] if fault and fault[0] == i else None
        prop(1, name, variants.get(error, raw))
        if error == "duplicate":
            prop(1, name, raw)
    prop(2, "Anchored", b"\x02\x01\x01")
    prop(2, "size", b"\x0e" + vectors((4, 4, 4), (4, 4, 4)))
    prop(2, "CFrame", b"\x10\x02\x02" + vectors((8, 2, 0), (-8, 2, 0)))
    prop(3, "CFrame", b"\x10\x02\x02" + vectors((-1, 1, 0), (1, 1, 0)))
    if not place:
        # A foreign class and a near-match key must stay opaque.
        prop(2, "Attachment0", OPAQUE)
        prop(2, "Attachment1", OPAQUE)
        prop(1, "Attachment2", OPAQUE)
    blocks.append(chunk(b"PRNT", b"\0" + u32(len(order)) + refs(order) + refs(parents)))
    return b"".join(blocks) + chunk(b"END\0", b"</roblox>")


def link_place():
    return link_fixture(place=True)


INSPECT_LINKS = """local rig = workspace.Rig
local a, b = rig.Cable.Attachment0, rig.Cable.Attachment1
assert(a == rig.Left.A and b == rig.Right.B)
assert(rig.Loose.Attachment0 == b and rig.Loose.Attachment1 == nil)
local out = {}
for _, endpoint in ipairs({a, b}) do
    local f = endpoint.WorldCFrame
    for _, v in ipairs({f.Position, f.RightVector, f.UpVector, -f.LookVector}) do
        table.insert(out, v.X)
        table.insert(out, v.Y)
        table.insert(out, v.Z)
    end
end
game:GetService("StudioTestService"):EndTest(out)
"""

# Swapped and repeated endpoints, explicit null, absent, dangling, wrong class and self.
PAIRS = ((9, 0), (0, 0), (-1, 9), (0, -1), (None, 0), (9, None), (None, None),
         (404, 9), (0, 404), (19, 24), (27, 36), (-2, -3))


def endpoints(row):
    return row["attachment0"], row["attachment1"]


class BinaryLinkTests(unittest.TestCase):
    def test_orders_and_world_frames(self):
        for data in (link_fixture(), link_place()):
            rows = expected(data, None)
            self.assertFalse(any(row["has_source"] for row in rows))
            self.assertEqual([(r["name"], r["referent"]) for r in rows[-7:]], [
                ("Rig", 12), ("Cable", 27), ("Left", 19), ("A", 0),
                ("Right", 24), ("B", 9), ("Loose", 36)])
            self.assertEqual([endpoints(r) for r in rows if r["class_name"] == "RopeConstraint"],
                             [(0, 9), (9, -1)])
            self.assertTrue(all(endpoints(r) == (None, None) for r in rows if r["class_name"] != "RopeConstraint"))
            frames = reference_frames(data)
            by_id = {r["referent"]: f["position"] for r, f in zip(rows, frames) if f}
            self.assertEqual(by_id, {0: dict(x=-7, y=3, z=0), 9: dict(x=7, y=3, z=0)})
        self.assertIn(OPAQUE, link_fixture())
        self.assertNotIn(OPAQUE, link_place())

    def test_raw_references(self):
        for pair in PAIRS:
            with self.subTest(pair=pair):
                rows = expected(link_fixture(pair=pair), None)
                self.assertEqual(endpoints(rows[1]), pair)
                self.assertEqual(endpoints(rows[-1]),
                                 tuple(None if t is None else v for t, v in zip(pair, (9, -1))))

    def test_reference_hosts(self):
        for kind in sorted(ATTACHMENT_HOSTS):
            with self.subTest(kind=kind):
                self.assertEqual(endpoints(expected(link_fixture(kind), None)[1]), (0, 9))
        for kind in ("Folder", "WeldConstraint", "RopeConstraintSuffix"):
            self.assertEqual(endpoints(expected(link_fixture(kind), None)[1]), (None, None))

    def test_invalid_columns(self):
        for fault in FAULTS:
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                expected(link_fixture(fault=fault), None)

    @unittest.skipUnless(shutil.which("blood"), "requires Blood 0.0.29")
    def test_release_links(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            probe = build(root)
            path = root / "Links.rbxm"
            cases = [link_place(), link_fixture("WeldConstraint")]
            cases.extend(link_fixture(kind) for kind in sorted(ATTACHMENT_HOSTS))
            cases.extend(link_fixture(pair=pair) for pair in PAIRS)
            for i, data in enumerate(cases):
                with self.subTest(case=i):
                    path.write_bytes(data)
                    out = subprocess.check_output([probe, path], cwd=root, timeout=15)
                    self.assertEqual(json.loads(out), expected(data, None))
                    self.assertEqual(path.read_bytes(), data)
            for fault in FAULTS:
                with self.subTest(fault=fault):
                    data = link_fixture(fault=fault)
                    path.write_bytes(data)
                    run = subprocess.run([probe, path], cwd=root, capture_output=True, timeout=15)
                    self.assertEqual(run.returncode, 1, run.stderr)
                    self.assertIn(b"hierarchy: byte", run.stderr)
                    self.assertEqual(run.stdout, b"")
                    self.assertEqual(path.read_bytes(), data)

    @unittest.skipUnless(os.environ.get("RUSTUDIO") and shutil.which("blood"),
                         "requires RUSTUDIO and Blood 0.0.29")
    def test_rustudio_links(self):
        data = link_place()
        compare_rustudio_frames(self, data, reference_frames(data), INSPECT_LINKS)

    @unittest.skipUnless(sys.platform == "linux" and os.environ.get("BLOODSTUDIO_PREVIEW_TEST") == "1",
                         "requires the rebuilt Linux editor and BLOODSTUDIO_PREVIEW_TEST=1")
    def test_native_links(self):
        display = Path(os.environ["BLOODSTUDIO_TEST_DISPLAY"]).resolve(strict=True)
        executable = (ROOT / "build" / "BloodStudio").resolve(strict=True)
        with tempfile.TemporaryDirectory(prefix="Link preview ") as tmp:
            home = Path(tmp)
            env = {k: os.environ[k] for k in ("PATH", "LD_LIBRARY_PATH") if k in os.environ}
            env.update(HOME=tmp, XDG_RUNTIME_DIR=tmp, LANG="C.UTF-8",
                       OFFSCREEN_DEBUG="1", G_DEBUG="fatal-criticals",
                       GSK_RENDERER="cairo", GTK_A11Y="none", GSETTINGS_BACKEND="memory")
            for key in ("CACHE", "CONFIG", "DATA", "STATE"):
                env[f"XDG_{key}_HOME"] = str(home / key.lower())
            place = home / "Links.rbxm"
            data = link_fixture()
            place.write_bytes(data)
            before = place.stat()
            result = subprocess.run([display, executable, "--self-test-binary", place],
                                    cwd=home, env=env, timeout=30, capture_output=True)
            self.assertEqual(place.read_bytes(), data)
            self.assertEqual(place.stat().st_ino, before.st_ino)
            self.assertEqual(place.stat().st_mtime_ns, before.st_mtime_ns)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(b"Binary preview passed", result.stdout.splitlines())
            self.assertRegex(result.stderr, rb"Shm buffers committed: [1-9]")


if __name__ == "__main__":
    unittest.main()
