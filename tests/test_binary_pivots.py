# SPDX-License-Identifier: GPL-3.0-only
"""Scriptless synthetic model pivots. See Rustudio attachment.rs at a00f0eb8."""
from itertools import product
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

from test_binary_attachments import (AXES, OPAQUE, ORIENTATIONS, build_probe, chunk,
                                     compare_rustudio_frames, expected, refs, string, u32, vectors)

FAULTS = ("ref-tag", "ref-size", "ref-duplicate", "offset-size", "offset-duplicate",
          "optional-tag", "matrix-tag", "matrix-short", "orientation", "missing-bool",
          "bad-bool", "bad-mask", "mask-short", "mask-long", "hidden-nan",
          "world-duplicate", "world-tag")


def pivot_fixture(rotation=10, *, kind="Model", primary=0, data="optional",
                  bounds="normal", fault=None):
    """Model hosts include forward, null and unknown refs in a different order than PRNT."""
    groups = [
        (kind, [34, 12, 56], ["Stored", "Rig", "Legacy"]),
        ("Part", [77, 0, 68], ["Right", "Beam", "Left"]),
        ("Attachment", [41, 42, 43, 44, 45], ["Mount", "Direct", "Socket", "Pin", "Mid"]),
        ("Tool", [90], ["Bounds"]),
    ]
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, len(groups), 12, 0)]
    for key, (cls, ids, _) in enumerate(groups):
        blocks.append(chunk(b"INST", u32(key) + string(cls) + b"\0" + u32(len(ids)) + refs(ids)))

    def prop(key, name, value, duplicate=False):
        blocks.extend([chunk(b"PROP", u32(key) + string(name) + value)] * (1 + duplicate))

    for key, (_, _, names) in enumerate(groups):
        prop(key, "Name", b"\x01" + b"".join(map(string, names)))
    targets = b"\x13" + refs([-1, primary, 404])
    if fault == "ref-size":
        targets = targets[:-1]
    if fault == "ref-tag":
        targets = b"\x12" + targets[1:]
    prop(0, "PrimaryPart", targets, fault == "ref-duplicate")
    # Legacy has a full matrix stored in a disabled slot. All bytes must
    # still be consumed and validated before the mask can discard the frame.
    matrix = struct.pack("<9f", 1, 0, 0, 0, 1, 0, 0, 0, 1)
    pos = (float("nan"), 1, 2) if fault == "hidden-nan" else (20, 1, 2)
    frames = b"\x10\x02\x02\0" + matrix + vectors((5, 6, 7), (0, 0, 0), pos)
    if data == "optional":
        value = b"\x1e" + frames + b"\x02\x01\x01\0"
        value = {
            "optional-tag": b"\x1d" + value[1:],
            "matrix-tag": b"\x1e\x0e" + value[2:],
            "matrix-short": value[:8] + value[-4:],
            "orientation": value[:2] + b"\x01" + value[3:],
            "missing-bool": value[:-4],
            "bad-bool": value[:-4] + b"\x01" + value[-3:],
            "bad-mask": value[:-1] + b"\x02",
            "mask-short": value[:-1],
            "mask-long": value + b"\0",
        }.get(fault, value)
        prop(0, "WorldPivotData", value)
    elif data == "plain":
        prop(0, "WorldPivotData", frames)
    world = b"\x10\x02\x02\x02" + vectors((4, 4, 4), (7, 7, 7), (1, 2, 3))
    prop(0, "WorldPivot", b"\x1e" + world if fault == "world-tag" else world, fault == "world-duplicate")
    offsets = b"\x10\x02\x20\x02" + vectors((33, 2, 1), (2, 1, -1), (4, 2, 1))
    prop(1, "PivotOffset", offsets[:-1] if fault == "offset-size" else offsets, fault == "offset-duplicate")
    if bounds != "missing":
        prop(1, "CFrame", bytes([16, 2, rotation, 10]) + vectors((2, 2, 2), (10, 2, -3), (-8, 0, 0)))
    right = (4, 2, 4) if bounds == "tie" else (2, 2, 2)
    prop(1, "size", b"\x0e" + vectors(right, (4, 2, 1), (8, 4, 4)))
    prop(2, "CFrame", b"\x10" + b"\x02" * 5 + vectors(*[(1, 0, 2)] * 5))
    # Property names on unrelated classes must never trigger typed decoding.
    for name in ("PrimaryPart", "WorldPivotData", "WorldPivot", "PivotOffset"):
        prop(2, name, OPAQUE)
    order = [12, 41, 0, 42, 34, 43, 56, 44, 90, 45, 68, 77]
    parents = [-1, 12, 12, 0, -1, 34, -1, 56, -1, 90, 90, 90]
    blocks.append(chunk(b"PRNT", b"\0" + u32(len(order)) + refs(order) + refs(parents)))
    return b"".join(blocks) + chunk(b"END\0", b"</roblox>")


def pivot_place():
    """Workspace with anchored geometry, no scripts, opaque properties or dangling refs."""
    groups = [
        ("Workspace", [1], ["Workspace"]),
        ("Model", [34, 12, 90], ["Stored", "Rig", "Bounds"]),
        ("Part", [77, 7, 68], ["Right", "Beam", "Left"]),
        ("Attachment", [41, 42, 43, 45], ["Mount", "Direct", "Socket", "Mid"]),
    ]
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, len(groups), 11, 0)]
    for key, (cls, ids, _) in enumerate(groups):
        service = cls == "Workspace"
        body = u32(key) + string(cls) + bytes([service]) + u32(len(ids)) + refs(ids)
        blocks.append(chunk(b"INST", body + (b"\x01" if service else b"")))

    def prop(key, name, value):
        blocks.append(chunk(b"PROP", u32(key) + string(name) + value))

    for key, (_, _, names) in enumerate(groups):
        prop(key, "Name", b"\x01" + b"".join(map(string, names)))
    prop(1, "PrimaryPart", b"\x13" + refs([-1, 7, -1]))
    prop(1, "WorldPivotData", b"\x1e\x10\x02\x02\x02" + vectors((5, 6, 7), (0, 0, 0), (0, 0, 0))
         + b"\x02\x01\0\0")
    prop(2, "Anchored", b"\x02\x01\x01\x01")
    prop(2, "size", b"\x0e" + vectors((2, 2, 2), (4, 2, 1), (8, 4, 4)))
    prop(2, "CFrame", b"\x10\x02\x0a\x0a" + vectors((2, 2, 2), (10, 2, -3), (-8, 0, 0)))
    prop(2, "PivotOffset", b"\x10\x02\x20\x02" + vectors((0, 0, 0), (2, 1, -1), (0, 0, 0)))
    prop(3, "CFrame", b"\x10" + b"\x02" * 4 + vectors(*[(1, 0, 2)] * 4))
    order = [1, 12, 41, 7, 42, 34, 43, 90, 45, 68, 77]
    parents = [-1, 1, 12, 12, 7, 1, 34, 1, 90, 90, 90]
    blocks.append(chunk(b"PRNT", b"\0" + u32(len(order)) + refs(order) + refs(parents)))
    return b"".join(blocks) + chunk(b"END\0", b"</roblox>")


INSPECT_PIVOTS = """local rig = workspace.Rig
local objects = {rig.Mount, rig.Beam.Direct, workspace.Stored.Socket, workspace.Bounds.Mid}
local out = {}
for _, obj in ipairs(objects) do
    local f = obj.WorldCFrame
    for _, v in ipairs({f.Position, f.RightVector, f.UpVector, -f.LookVector}) do
        table.insert(out, v.X)
        table.insert(out, v.Y)
        table.insert(out, v.Z)
    end
end
game:GetService("StudioTestService"):EndTest(out)
"""


def apply(frame, vector, point=True):
    return [sum(t * frame[a][w] for t, a in zip(vector, AXES))
            + (frame["position"][w] if point else 0) for w in "xyz"]


def compose(first, second):
    if second is None:
        return first
    return {key: dict(zip("xyz", apply(first, [second[key][w] for w in "xyz"], key == "position")))
            for key in ("position", *AXES)}


def box_pivot(parts):
    """Independently enumerate physical corners, then project onto the winning basis."""
    if any(not p["cframe"] or not p["size"] for p in parts):
        return None
    clouds = [[apply(p["cframe"], [s*p["size"][w]/2 for s, w in zip(signs, "xyz")])
               for signs in product((-1, 1), repeat=3)] for p in parts]

    def footprint(index):
        x, _, z = zip(*clouds[index])
        return (max(x) - min(x)) * (max(z) - min(z))

    basis = parts[max(range(len(parts)), key=footprint)]["cframe"]
    local = []
    for axis in AXES:
        coords = [sum(t * basis[axis][w] for t, w in zip(point, "xyz"))
                  for cloud in clouds for point in cloud]
        local.append((min(coords) + max(coords))/2)
    return dict(basis, position=dict(zip("xyz", apply(basis, local, False))))


def model_reference(rows):
    by_id = {node["referent"]: node for node in rows}

    def parent_frame(host):
        if host["class_name"] == "Part":
            return host["cframe"]
        part = by_id.get(host["primary_part"])
        if part and part["class_name"] == "Part" and part["cframe"]:
            return compose(part["cframe"], part["pivot_offset"])
        return host["world_pivot_data"] or host["world_pivot"] or box_pivot([
            p for p in rows if p["parent"] == host["referent"] and p["class_name"] == "Part"])

    result = []
    for row in rows:
        base = parent_frame(by_id[row["parent"]]) if row["class_name"] == "Attachment" else None
        result.append(compose(base, row["cframe"]) if base else None)
    return result


def variants():
    for kind, rotation in product(("Model", "Actor"), ORIENTATIONS):
        yield pivot_fixture(rotation, kind=kind)
    for data, primary in product(("optional", "plain", "absent"), (-1, 404)):
        yield pivot_fixture(data=data, primary=primary)
    yield pivot_fixture(bounds="tie")
    yield pivot_fixture(bounds="missing")


class PivotTests(unittest.TestCase):
    def test_pivot_place(self):
        rows = expected(pivot_place(), None)
        self.assertEqual(len(rows), 11)
        self.assertFalse(any(r["has_source"] for r in rows))
        self.assertTrue(all(r["anchored"] == 1 for r in rows if r["class_name"] == "Part"))
        place = [f for f in model_reference(rows) if f]
        model = model_reference(expected(pivot_fixture(), None))
        self.assertEqual(place, [model[i] for i in (1, 3, 5, 9)])

    @unittest.skipUnless(os.environ.get("RUSTUDIO") and shutil.which("blood"),
                         "requires RUSTUDIO and Blood 0.0.26")
    def test_rustudio_pivots(self):
        data = pivot_place()
        compare_rustudio_frames(self, data, model_reference(expected(data, None)), INSPECT_PIVOTS)

    def test_pivot_precedence(self):
        rows = expected(pivot_fixture(), None)
        self.assertEqual([r["name"] for r in rows], [
            "Rig", "Mount", "Beam", "Direct", "Stored", "Socket", "Legacy", "Pin",
            "Bounds", "Mid", "Left", "Right"])
        self.assertEqual(rows[0]["primary_part"], 0)
        self.assertIsNone(rows[4]["primary_part"])
        self.assertIsNone(rows[6]["primary_part"])
        self.assertIsNone(rows[6]["world_pivot_data"])
        self.assertEqual(rows[2]["pivot_offset"]["position"], dict(x=2, y=1, z=-1))
        frames = model_reference(rows)
        positions = [f["position"] for f in frames if f]
        self.assertEqual(positions, [dict(zip("xyz", p)) for p in [
            (9, 6, -5), (10, 3, -1), (6, 6, 9), (2, 2, 5), (-3.5, 1, 2.5)]])
        self.assertEqual(frames[1]["right"], dict(x=0, y=0, z=-1))
        self.assertEqual(frames[3]["right"], dict(x=0, y=1, z=0))
        self.assertTrue(all(rows[1][k] is None for k in (
            "primary_part", "world_pivot", "world_pivot_data", "pivot_offset")))

    def test_variants(self):
        for data in variants():
            rows = expected(data, None)
            frames = model_reference(rows)
            if rows[2]["cframe"]:
                self.assertEqual(frames[9]["right"], dict(x=0, y=1, z=0))
            else:
                self.assertIsNone(frames[9])
                self.assertIsNone(frames[3])
            if rows[0]["primary_part"] is None:
                self.assertEqual(frames[1]["position"], dict(x=1, y=0, z=2) if rows[0]["world_pivot_data"]
                                 else dict(x=8, y=7, z=9))
        plain = model_reference(expected(pivot_fixture(data="plain"), None))
        self.assertEqual(plain[7]["position"], dict(x=21, y=1, z=4))

    def test_invalid_columns(self):
        for fault in FAULTS:
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                expected(pivot_fixture(fault=fault), None)

    @unittest.skipUnless(shutil.which("blood"), "requires Blood 0.0.26")
    def test_release(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            probe = build_probe(root)
            path = root / "Pivot.rbxm"
            for index, data in enumerate(variants()):
                with self.subTest(index=index):
                    path.write_bytes(data)
                    output = subprocess.check_output([probe, path], cwd=root, timeout=15)
                    reference = model_reference(expected(data, None))
                    self.assertEqual(list(map(json.loads, output.splitlines())), [reference, reference])
                    self.assertEqual(path.read_bytes(), data)
            for fault in FAULTS:
                with self.subTest(fault=fault):
                    data = pivot_fixture(fault=fault)
                    path.write_bytes(data)
                    result = subprocess.run([probe, path], cwd=root, capture_output=True, timeout=15)
                    self.assertEqual(result.returncode, 1, result.stderr)
                    self.assertIn(b"hierarchy: byte", result.stderr)
                    self.assertEqual(result.stdout, b"")
                    self.assertEqual(path.read_bytes(), data)


if __name__ == "__main__":
    unittest.main()
