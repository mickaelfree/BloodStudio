# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic RBXM/RBXL rigs. Only the optional Rustudio Play test runs a fixed inspector."""
import re
import itertools
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "studio/inspect"))
try:
    from check_hierarchy import expected
    from check_typed import OPAQUE, chunk, refs, string, u32, vectors
finally:
    sys.path.pop(0)


# Right and Up must use distinct axes. Code 10 rotates +90 degrees about Z.
ORIENTATIONS = tuple(1 + 6*a + b for a in range(6) for b in range(6) if a % 3 != b % 3)
AXES = ("right", "up", "back")


POSE_FAULTS = ("short", "long", "type", "duplicate", "orientation", "nan", "inf")


def attachment_fixture(rotation=10, *, posed=False, fault=None):
    """Beam → Mount → Tip → Joint, plus two attachments with no known world frame."""
    groups = [
        ("Model", [43], ["Rig"]),
        ("Part", [77], ["Beam"]),
        # Deliberately disjoint from PRNT order. Zero is a valid referent.
        ("Attachment", [6, 12, 0, 51], ["Floating", "Orphan", "Tip", "Mount"]),
        ("Bone", [28], ["Joint"]),
        ("MeshPart", [95], ["Unplaced"]),
    ]
    if posed:
        groups[2][1].append(14)
        groups[2][2].append("Socket")
    count = sum(len(ids) for _, ids, _ in groups)
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, len(groups), count, 0)]

    def prop(key, name, payload):
        blocks.append(chunk(b"PROP", u32(key) + string(name) + payload))

    for key, (kind, ids, _) in enumerate(groups):
        body = u32(key) + string(kind) + b"\0" + u32(len(ids)) + refs(ids)
        blocks.append(chunk(b"INST", body))
    for key, (_, _, names) in enumerate(groups):
        prop(key, "Name", b"\x01" + b"".join(map(string, names)))
    prop(1, "size", b"\x0e" + vectors((8, 2, 2)))
    prop(1, "CFrame", bytes([16, rotation]) + vectors((10, 2, -3)))
    prop(1, "Anchored", b"\x02\x01")
    # Three identities then a full row-major +90 degree rotation about X.
    mount = struct.pack("<9f", 1, 0, 0, 0, 0, -1, 0, 1, 0)
    positions = [(1, -3, 5), (7, -2, 8), (0, 1, 2), (2, 1, 0)]
    rotations = b"\x02\x02\x02\0" + mount
    if posed:
        rotations += b"\x02"
        positions.append((1, 0, 2))
    prop(2, "CFrame", b"\x10" + rotations + vectors(*positions))
    prop(2, "UnknownRigField", OPAQUE)
    prop(3, "CFrame", b"\x10\x02" + vectors((0, 0, 1)))
    prop(4, "size", b"\x0e" + vectors((1, 1, 1)))
    order = [28, 0, 51, 77, 6, 95, 43, 12]
    parents = [0, 51, 77, 43, 95, 43, -1, -1]
    if posed:
        order.append(14)
        parents.append(28)
        # The same property name on a Part must stay opaque. Code 32 on
        # Joint is a +90 degree rotation about Y, applied before translation.
        prop(1, "Transform", OPAQUE)
        pose = b"\x10\x20" + vectors((2, 1, -1))
        malformed = {
            "short": pose[:-1], "long": pose + b"\0", "type": b"\x0e" + pose[1:],
            "orientation": b"\x10\x01" + pose[2:],
            "nan": pose[:2] + vectors((float("nan"), 1, -1)),
            "inf": pose[:2] + vectors((2, float("inf"), -1)),
        }
        prop(3, "Transform", malformed.get(fault, pose))
        if fault == "duplicate":
            prop(3, "Transform", pose)
    blocks.append(chunk(b"PRNT", b"\0" + u32(len(order)) + refs(order) + refs(parents)))
    return b"".join(blocks) + chunk(b"END\0", b"</roblox>")


def reference_place():
    """Only the resolvable chain, with a service root and no scripts or unknown properties."""
    groups = [("Workspace", [43], ["Workspace"]), ("Part", [77], ["Beam"]),
              ("Attachment", [19, 51], ["Tip", "Mount"]), ("Bone", [28], ["Joint"])]
    blocks = [struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, len(groups), 5, 0)]

    def prop(key, name, payload):
        blocks.append(chunk(b"PROP", u32(key) + string(name) + payload))

    for key, (kind, ids, _) in enumerate(groups):
        service = kind == "Workspace"
        body = u32(key) + string(kind) + bytes([service]) + u32(len(ids)) + refs(ids)
        blocks.append(chunk(b"INST", body + (b"\x01" if service else b"")))
    for key, (_, _, names) in enumerate(groups):
        prop(key, "Name", b"\x01" + b"".join(map(string, names)))
    prop(1, "size", b"\x0e" + vectors((8, 2, 2)))
    prop(1, "Anchored", b"\x02\x01")
    prop(1, "CFrame", b"\x10\x0a" + vectors((10, 2, -3)))
    mount = struct.pack("<9f", 1, 0, 0, 0, 0, -1, 0, 1, 0)
    prop(2, "CFrame", b"\x10\x02\0" + mount + vectors((0, 1, 2), (2, 1, 0)))
    prop(3, "CFrame", b"\x10\x02" + vectors((0, 0, 1)))
    blocks.append(chunk(b"PRNT", b"\0" + u32(5) + refs([28, 19, 51, 77, 43])
                        + refs([19, 51, 77, 43, -1])))
    return b"".join(blocks) + chunk(b"END\0", b"</roblox>")


INSPECTOR = """local mount = workspace.Beam.Mount
local tip = mount.Tip
local out = {}
for _, obj in ipairs({mount, tip, tip.Joint}) do
    local f = obj.WorldCFrame
    for _, v in ipairs({f.Position, f.RightVector, f.UpVector, -f.LookVector}) do
        table.insert(out, v.X)
        table.insert(out, v.Y)
        table.insert(out, v.Z)
    end
end
game:GetService("StudioTestService"):EndTest(out)
"""


def reference_frames(data, transformed=False):
    """Probe the local origin and basis tips up each chain independently."""
    rows = expected(data, None)
    lookup = {row["referent"]: row for row in rows}

    def apply(point, frame):
        return tuple(frame["position"][w] + sum(t * frame[a][w] for t, a in zip(point, AXES))
                     for w in "xyz")

    def world(row):
        chain = []
        while row and row["class_name"] in {"Attachment", "Bone"}:
            # WorldCFrame of the Bone itself excludes its own pose.
            if (chain or transformed) and row["class_name"] == "Bone" and row["bone_transform"] is not None:
                chain.append(row["bone_transform"])
            chain.append(row["cframe"])
            row = lookup.get(row["parent"])
        if not chain or not row or row["class_name"] not in {"Part", "MeshPart"}:
            return None
        chain.append(row["cframe"])
        if None in chain:
            return None
        points = [(0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1)]
        for frame in chain:
            points = [apply(p, frame) for p in points]
        origin = points[0]
        result = {"position": dict(zip("xyz", origin))}
        for name, tip in zip(AXES, points[1:]):
            result[name] = dict(zip("xyz", (t - o for t, o in zip(tip, origin))))
        return result

    return [world(row) for row in rows]


DRIVER = r"""namespace native_editor

pub fn main() -> u8 needs { std.sys.Stdio, std.sys.Env, std.sys.Fs } {
    let args = std.os.args()
    if args.len() != 1 { return 2 }
    try {
        let data = std.sys.Fs.read_regular_bounded(args[0], 8388608)?
        let nodes = inspect.hierarchy(data)?
        let frames = attachment_frames(nodes)
        let posed = transformed_attachments(nodes)
        std.sys.Stdio.write_out(std.json.encode(frames))?
        std.sys.Stdio.write_out("\n")?
        std.sys.Stdio.write_out(std.json.encode(posed))?
        0
    } catch {
        inspect.Invalid { at, reason } => {
            std.sys.Stdio.eprintln("hierarchy: byte $at $reason")
            1
        },
        std.sys.IoError { .. } => 2,
    }
}
"""


def copy_packages(work, *wanted):
    """These packages of studio/ in `work`, with every package that they hold. Gives their folders."""
    studio = ROOT / "studio"
    folders = {}
    for file in studio.rglob("package.blood"):
        found = re.search(r'name: "([^"]+)"', file.read_text())
        if found:
            folders[found[1]] = file.parent.relative_to(studio).as_posix()
    members, queue = [], list(wanted)
    while queue:
        folder = folders[queue.pop(0)]
        if folder in members:
            continue
        members.append(folder)
        (work / folder).mkdir(parents=True, exist_ok=True)
        for file in (studio / folder).glob("*.blood"):
            shutil.copyfile(file, work / folder / file.name)
        queue += re.findall(r'Dep \{ name: "([^"]+)"', (studio / folder / "package.blood").read_text())
    return members


def build_probe(work):
    studio = ROOT / "studio"
    held = copy_packages(work, "inspect", "scene")
    (work / "workspace.blood").write_text(
        'Workspace { members: %s, toolchain: "0.0.29" }\n' % json.dumps(["native", *held]))
    native = work / "native"
    native.mkdir()
    (native / "package.blood").write_text(
        'Package { name: "native_editor", entry: "native_editor.main", caps: [.Stdio, .Env, .Fs], '
        'deps: [Dep { name: "scene" }, Dep { name: "inspect", caps: [.Stdio, .Fs] }] }\n')
    (native / "main.blood").write_text(DRIVER)
    for source in ("attachment_frames.blood", "model_pivots.blood"):
        shutil.copyfile(studio / "native" / source, native / source)
    program = work / ("rig.exe" if os.name == "nt" else "rig")
    subprocess.run(["blood", "build", "--release", "native_editor.main", "--opt", "3", "-o", program],
                   check=True, cwd=work, timeout=180)
    return program


def compare_rustudio_frames(case, data, reference, inspector):
    """Run only generated, scriptless places in an isolated offline session."""
    case.assertFalse(any(row["has_source"] for row in expected(data, None)))
    rustudio = Path(shutil.which(os.environ["RUSTUDIO"]) or os.environ["RUSTUDIO"]).resolve(strict=True)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        place = root / "Synthetic.rbxl"
        place.write_bytes(data)
        probe = build_probe(root)
        output = subprocess.check_output([probe, place], cwd=root, timeout=15)
        rest, posed = map(json.loads, output.splitlines())
        case.assertEqual(rest, reference)
        case.assertEqual(rest, posed)
        case.assertEqual(place.read_bytes(), data)
        env = {k: os.environ[k] for k in ("PATH", "LD_LIBRARY_PATH", "RUSTUDIO_API_DUMP",
                                        "SYSTEMROOT", "WINDIR") if k in os.environ}
        env.update(HOME=tmp, USERPROFILE=tmp, RUSTUDIO_OFFLINE="1", RUSTUDIO_NO_NETWORK="1",
                   RUSTUDIO_NO_STUDIO_FETCH="1", RUSTUDIO_NO_UPDATE_CHECK="1",
                   RUSTUDIO_DETERMINISTIC="1", RUSTUDIO_NO_AUTO_TELEMETRY="1")
        for kind in ("CACHE", "CONFIG", "DATA", "STATE"):
            path = root / kind.lower()
            path.mkdir()
            env[f"XDG_{kind}_HOME"] = str(path)
        (root / "inspect.luau").write_text(inspector, encoding="utf-8")
        result = root / "result.json"
        subprocess.run([rustudio, place, "--no-render", "--no-ui", "--no-plugins", "--no-addons",
                        "--play", "--fixed-dt", "1/60", "--luau", "server", "inspect.luau@0.5",
                        "--seconds", "2", "--result", result, "--fail-on-error"],
                       cwd=root, env=env, timeout=60, check=True)
        proof = json.loads(result.read_text(encoding="utf-8"))
        case.assertEqual(proof["ended"], "EndTest")
        case.assertEqual(proof["errors"], 0)
        values = [frame[key][axis] for frame in rest if frame is not None
                  for key in ("position", *AXES) for axis in "xyz"]
        case.assertEqual(len(proof["end_test_value"]), len(values))
        for actual, value in zip(proof["end_test_value"], values):
            case.assertAlmostEqual(actual, value, delta=1e-4)
        case.assertEqual(place.read_bytes(), data)


class AttachmentFrameTests(unittest.TestCase):
    def test_scriptless_place(self):
        data = reference_place()
        rows = expected(data, None)
        self.assertEqual([r["name"] for r in rows], ["Workspace", "Beam", "Mount", "Tip", "Joint"])
        self.assertFalse(any(r["has_source"] for r in rows))
        self.assertEqual(reference_frames(data), reference_frames(attachment_fixture())[:5])

    @unittest.skipUnless(os.environ.get("RUSTUDIO") and shutil.which("blood"),
                         "requires RUSTUDIO and Blood 0.0.29")
    def test_rustudio_world_frames(self):
        data = reference_place()
        compare_rustudio_frames(self, data, reference_frames(data), INSPECTOR)

    def test_rig(self):
        data = attachment_fixture()
        self.assertIn(OPAQUE, data)
        rows = expected(data, None)
        self.assertEqual([(r["name"], r["depth"]) for r in rows], [
            ("Rig", 0), ("Beam", 1), ("Mount", 2), ("Tip", 3), ("Joint", 4),
            ("Unplaced", 1), ("Floating", 2), ("Orphan", 0)])
        self.assertFalse(any(r["has_source"] for r in rows))
        self.assertIsNone(rows[5]["cframe"])
        self.assertEqual(rows[3]["cframe"]["position"], dict(x=0, y=1, z=2))
        frames = reference_frames(data)
        self.assertEqual([i for i, f in enumerate(frames) if f], [2, 3, 4])
        for frame, point in zip(frames[2:5], [(9, 4, -3), (11, 4, -2), (12, 4, -2)]):
            self.assertEqual(frame["position"], dict(zip("xyz", point)))
            self.assertEqual(frame["right"], dict(x=0, y=1, z=0))
            self.assertEqual(frame["up"], dict(x=0, y=0, z=1))
            self.assertEqual(frame["back"], dict(x=1, y=0, z=0))

    def test_all_parent_rotations(self):
        bases = set()
        for code in ORIENTATIONS:
            data = attachment_fixture(code)
            frames = reference_frames(data)
            self.assertEqual(frames, reference_frames(data, True))
            posed = attachment_fixture(code, posed=True)
            rest = reference_frames(posed)
            deformed = reference_frames(posed, True)
            self.assertEqual(rest[:5] + rest[6:], frames)
            self.assertEqual([i for i in range(len(rest)) if rest[i] != deformed[i]], [4])
            self.assertEqual([i for i, f in enumerate(frames) if f], [2, 3, 4])
            bases.add(tuple(frames[2][axis][w] for axis in AXES for w in "xyz"))
            tip, joint = (frame["position"] for frame in frames[3:5])
            for w in "xyz":
                self.assertEqual(joint[w] - tip[w], frames[3]["back"][w])
        self.assertEqual(len(bases), 24)

    def test_bone_pose_affects_descendant(self):
        data = attachment_fixture(posed=True)
        rows = expected(data, None)
        self.assertEqual([r["name"] for r in rows if r["bone_transform"]], ["Joint"])
        self.assertEqual(rows[4]["bone_transform"]["position"], dict(x=2, y=1, z=-1))
        self.assertEqual(rows[4]["cframe"]["position"], dict(x=0, y=0, z=1))
        self.assertEqual((rows[5]["name"], rows[5]["depth"]), ("Socket", 5))
        frames = reference_frames(data)
        self.assertEqual(frames[:5] + frames[6:], reference_frames(attachment_fixture()))
        self.assertEqual(frames[5], dict(position=dict(x=10, y=8, z=-1),
                                         right=dict(x=-1, y=0, z=0),
                                         up=dict(x=0, y=0, z=1),
                                         back=dict(x=0, y=1, z=0)))

        posed = reference_frames(data, True)
        self.assertEqual(posed[4], dict(frames[5], position=dict(x=11, y=6, z=-1)))
        self.assertEqual(posed[5], frames[5])

    def test_malformed_poses(self):
        for fault in POSE_FAULTS:
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                expected(attachment_fixture(posed=True, fault=fault), None)

    @unittest.skipUnless(shutil.which("blood"), "requires Blood 0.0.29")
    def test_release_frames(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            probe = build_probe(work)
            place = work / "Rig.rbxm"
            for code, posed in itertools.product(ORIENTATIONS, (False, True)):
                with self.subTest(rotation=code, posed=posed):
                    data = attachment_fixture(code, posed=posed)
                    place.write_bytes(data)
                    output = subprocess.check_output([probe, place], cwd=work, timeout=15)
                    rest, deformed = output.splitlines()
                    self.assertEqual(json.loads(rest), reference_frames(data))
                    self.assertEqual(json.loads(deformed), reference_frames(data, True))
                    self.assertEqual(place.read_bytes(), data)
            for fault in POSE_FAULTS:
                with self.subTest(fault=fault):
                    data = attachment_fixture(posed=True, fault=fault)
                    place.write_bytes(data)
                    run = subprocess.run([probe, place], cwd=work, capture_output=True, timeout=15)
                    self.assertEqual(run.returncode, 1, run.stderr)
                    self.assertEqual(run.stdout, b"")
                    self.assertIn(b"hierarchy: byte", run.stderr)
                    self.assertEqual(place.read_bytes(), data)


if __name__ == "__main__":
    unittest.main()
