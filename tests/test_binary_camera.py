# SPDX-License-Identifier: GPL-3.0-only
"""Orbit wheel followed by pan. Only numerical camera state is compared.

The optimized probes exercise Blood's scene module and a small Rust oracle.
They do not launch either editor, capture GTK events or measure performance.
"""
import itertools
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
DISTANCES = (0.5, 1.0, 12.5, 30.0, 80.0, 99999.0)
POSES = ((0.0, 0.0), (0.6, 0.47), (3.2, -1.55), (5.8, 1.55))
WHEELS = (-200.0, -1.0, -0.25, 0.0, 0.125, 1.0, 200.0)
DRAGS = ((0.0, 0.0), (-10.5, 42.0), (52.0, -37.25))
ORIGIN = (13.0, -7.0, 3.0)


def cases():
    for d, (yaw, pitch), n, fine, (dx, dy) in itertools.product(
            DISTANCES, POSES, WHEELS, (0, 1), DRAGS):
        yield d, yaw, pitch, n, fine, dx, dy


def f32(x):
    return struct.unpack("f", struct.pack("f", x))[0]


def expected(case):
    d, yaw, pitch, n, fine, dx, dy = map(f32, case)
    # Intersect the permitted per-event range with the global camera limits.
    goal = d - n * (f32(0.2) if fine else 15.0)
    distance = f32(min(100000.0, d * 1.75 + 2, max(0.5, d / 2, goal)))
    k = max(distance, 1.0) * f32(0.0016)
    sx, cx = math.sin(yaw), math.cos(yaw)
    sy, cy = math.sin(pitch), math.cos(pitch)
    return (distance, yaw, pitch, 13 - k*(dx*cx + dy*sx*sy),
            -7 + k*dy*cy, 3 + k*(dx*sx - dy*cx*sy))


def blood_driver():
    # Build small loops over the same Cartesian product as the Rust input.
    def array(values):
        return "[" + ", ".join(f"{n}f32" for n in values) + "]"

    calls = []
    for dx, dy in DRAGS:
        calls.append(f"            check_pose(mut out, d, yaw, pitch, n, fine, {dx}, {dy})")
    poses = [f"        check_wheels(mut out, d, {yaw}, {pitch})" for yaw, pitch in POSES]
    return r"""namespace probe

priv fn check_pose(mut out: str, d: f32, yaw: f32, pitch: f32, n: f32, fine: bool, dx: f32, dy: f32) {
    let c = scene.Camera { target: scene.vec(13.0, -7.0, 3.0), yaw, pitch, distance: d }
    c.orbit_wheel(n, fine)
    c.orbit_pan(dx, dy)
    let p = c.target
    out.push("${c.distance} ${c.yaw} ${c.pitch} ${p.x} ${p.y} ${p.z}\n")
}

priv fn check_wheels(mut out: str, d: f32, yaw: f32, pitch: f32) {
    for n in @WHEELS@ {
        for fine in [false, true] {
@CALLS@
        }
    }
}

pub fn main() -> u8 needs { std.sys.Stdio } {
    let out = ""
    for d in @DISTANCES@ {
@POSES@
    }
    std.sys.Stdio.write_out(out) catch { std.sys.IoError { .. } => return 1 }
    0
}
""".replace("@DISTANCES@", array(DISTANCES)).replace("@WHEELS@", array(WHEELS)).replace(
        "@CALLS@", "\n".join(calls)).replace("@POSES@", "\n".join(poses))


def build_blood(work, exe):
    (work / "scene").mkdir()
    for source in (ROOT / "studio/scene").glob("*.blood"):
        shutil.copyfile(source, work / "scene" / source.name)
    (work / "probe").mkdir()
    (work / "workspace.blood").write_text(
        'Workspace { members: ["probe", "scene"], toolchain: "0.0.26" }\n')
    (work / "probe/package.blood").write_text(
        'Package { name: "probe", entry: "probe.main", caps: [.Stdio], '
        'deps: [Dep { name: "scene" }] }\n')
    (work / "probe/main.blood").write_text(blood_driver())
    subprocess.run(["blood", "build", "--release", "probe.main", "--opt", "3", "-o", exe],
                   cwd=work, check=True, timeout=180)


class CameraParityTests(unittest.TestCase):
    def test_vectors(self):
        rows = list(cases())
        self.assertEqual(len(set(rows)), 1008)
        self.assertNotIn("@", blood_driver())
        for row in rows:
            d, yaw, pitch, n, fine, dx, dy = row
            distance, _, _, *target = expected(row)
            self.assertTrue(0.5 <= distance <= 100000.0)
            self.assertTrue(d/2 <= distance <= d*1.75+2)
            self.assertLessEqual((distance-d)*n, 0)
            if dx == dy == 0:
                self.assertEqual(tuple(target), ORIGIN)
            # Panning stays orthogonal to the line of sight at any angle.
            length = max(distance, 1) * f32(0.0016) * math.hypot(dx, dy)
            self.assertAlmostEqual(math.dist(ORIGIN, target), length, delta=1e-8)
            a, b = map(f32, (yaw, pitch))
            back = (math.sin(a)*math.cos(b), math.sin(b), math.cos(a)*math.cos(b))
            self.assertAlmostEqual(sum((t-o)*v for t, o, v in zip(target, ORIGIN, back)),
                                   0, delta=1e-8)
        self.assertEqual([expected((12.5, 0, 0, n, 0, 0, 0))[0] for n in (-3, 0, 2)],
                         [23.875, 12.5, 6.25])
        self.assertAlmostEqual(expected((30, 0, 0, 1, 1, 0, 0))[0], 29.8, places=5)

    @unittest.skipUnless(shutil.which("rustc") and shutil.which("blood"),
                         "requires rustc and Blood 0.0.26")
    def test_release_orbit(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            suffix = ".exe" if os.name == "nt" else ""
            rust, blood = (work / (name + suffix) for name in ("reference", "actual"))
            subprocess.run(["rustc", "--edition=2021", "-O", ROOT / "tests/camera_reference.rs",
                            "-o", rust], cwd=work, check=True, timeout=60)
            build_blood(work, blood)
            rows = list(cases())
            inputs = "".join(" ".join(map(str, row)) + "\n" for row in rows)
            ref = subprocess.check_output([rust], input=inputs, cwd=work, text=True, timeout=30)
            actual = subprocess.check_output([blood], cwd=work, text=True, timeout=30)
            self.assertEqual(len(ref.splitlines()), len(rows))
            self.assertEqual(len(actual.splitlines()), len(rows))
            for row, left, right in zip(rows, ref.splitlines(), actual.splitlines()):
                rust_result, blood_result = [list(map(float, s.split())) for s in (left, right)]
                self.assertEqual(len(rust_result), 6)
                self.assertEqual(len(blood_result), 6)
                # Allow f32 basis normalization and cancellation in each axis.
                length = max(expected(row)[0], 1) * 0.0016 * math.hypot(*row[-2:])
                for i, (r, b, e) in enumerate(zip(rust_result, blood_result, expected(row))):
                    tol = 5e-7 * max(1.0, abs(e), length if i >= 3 else 0)
                    self.assertAlmostEqual(r, e, delta=tol, msg=(row, i, "Rust"))
                    self.assertAlmostEqual(b, r, delta=tol, msg=(row, i, "Blood"))


if __name__ == "__main__":
    unittest.main()
