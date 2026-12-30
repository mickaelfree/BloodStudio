# SPDX-License-Identifier: GPL-3.0-only
"""Compare the C binary picker with independent 3D ray/box intersections.

Synthetic geometry only. Projection here supplies inputs, not a test of the
Blood camera, GTK event delivery or Rustudio's executable.
"""
import ctypes as c
import math
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


NATIVE = Path(__file__).resolve().parents[1] / "studio/native"
FOCAL = 480 * 0.714074
MISS = (1 << 64) - 1
HARNESS = r"""
#include "binary_faces.h"

uint64_t pick(const BsBinaryFace *faces, size_t count, double zoom, double x,
              double y, unsigned locks) {
    BsBinaryStyle styles[2] = {{.locked=locks&1, .transparency=1},
                               {.locked=(locks>>1)&1}};
    BsBinaryFit fit = {23.25, 16.75, zoom};
    return bs_binary_pick(faces, count, fit, x, y, styles, 2);
}
"""


class Face(c.Structure):
    _fields_ = [("index", c.c_uint64), ("xy", c.c_float * 8),
                ("shade", c.c_float), ("inv_z", c.c_float * 4)]


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


class Box:
    def __init__(self, center, half, yaw, pitch):
        self.center = center
        self.half = half
        s, t = math.sin(yaw), math.cos(yaw)
        p, q = math.sin(pitch), math.cos(pitch)
        self.axes = ((t, 0, -s), (s*p, q, t*p), (s*q, -p, t*q))

    def entry(self, ray):
        # The eye is the origin. Restrict its ray to the interval between
        # each pair of parallel planes. All fixture boxes lie beyond z=0.1.
        near, far = 0.0, math.inf
        for axis, radius in zip(self.axes, self.half):
            center = dot(axis, self.center)
            slope = dot(axis, ray)
            if abs(slope) < 1e-12:
                if abs(center) > radius:
                    return math.inf
                continue
            t1, t2 = (center - radius) / slope, (center + radius) / slope
            near = max(near, min(t1, t2))
            far = min(far, max(t1, t2))
        return near if near <= far else math.inf

    def project(self, index):
        # Render only the face toward the eye on each visible axis.
        for i, axis in enumerate(self.axes):
            center = dot(self.center, axis)
            if abs(center) <= self.half[i]:
                continue
            xy, inv_z = [], []
            for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                signs = [0, 0, 0]
                signs[i] = -math.copysign(1, center)
                signs[(i+1) % 3], signs[(i+2) % 3] = u, v
                offsets = [k * r for k, r in zip(signs, self.half)]
                x, y, z = (base + dot(column, offsets)
                           for base, column in zip(self.center, zip(*self.axes)))
                assert z > 0.1
                xy.extend((320 + FOCAL*x/z, 240 - FOCAL*y/z))
                inv_z.append(1/z)
            yield Face(index, tuple(xy), 1, tuple(inv_z))


BLOOD_DRIVER = r"""namespace probe

pub fn main() -> u8 needs { std.sys.Stdio } {
    let cam = scene.Camera { target: scene.vec(0.0, 0.0, 0.0), yaw: 0.0, pitch: 0.0, distance: 11.0 }
    let boxes: Vec<scene.OrientedBox> = []
    for sign in [1.0f32, -1.0f32] {
        let id = if sign > 0.0 { 1u64 } else { 2u64 }
        boxes.push(scene.OrientedBox {
            id, center: cam.target, size: scene.vec(8.0, 6.0, 0.5),
            right: scene.vec(0.8, 0.0, -0.6 * sign), up: scene.vec(0.0, 1.0, 0.0),
            back: scene.vec(0.6 * sign, 0.0, 0.8)
        })
    }
    let faces = cam.oriented_faces(boxes, 640.0, 480.0)
    let results = ""
    for row in 0u64..31 {
        for col in 0u64..41 {
            let x = 13.25f32 + col.to_f32() * 15.0
            let y = 11.75f32 + row.to_f32() * 15.0
            let id = scene.hit_faces(faces, x, y)
            results.push("$id ")
        }
    }
    std.sys.Stdio.write_out(results) catch { std.sys.IoError { .. } => return 1 }
    0
}
"""


def panel_grid():
    # The reference eye faces positive Z. Reflect the Blood camera's
    # negative-Z view by reversing the two yaw angles.
    boxes = [Box((0, 0, 11), (4, 3, 0.25), sign * math.asin(0.6), 0)
             for sign in (-1, 1)]
    for row in range(31):
        for col in range(41):
            x, y = 13.25 + 15*col, 11.75 + 15*row
            ray = ((x-320)/FOCAL, (240-y)/FOCAL, 1)
            depths = [box.entry(ray) for box in boxes]
            yield 0 if min(depths) == math.inf else 1 + depths.index(min(depths))


class BloodDepthTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("blood"), "requires Blood 0.0.26")
    def test_release_camera_on_crossed_panels(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "scene").mkdir()
            for src in (NATIVE.parent / "scene").glob("*.blood"):
                shutil.copyfile(src, root / "scene" / src.name)
            (root / "probe").mkdir()
            (root / "workspace.blood").write_text(
                'Workspace { members: ["probe", "scene"], toolchain: "0.0.26" }\n')
            (root / "probe/package.blood").write_text(
                'Package { name: "probe", entry: "probe.main", caps: [.Stdio], '
                'deps: [Dep { name: "scene" }] }\n')
            (root / "probe/main.blood").write_text(BLOOD_DRIVER)
            program = root / ("pick.exe" if os.name == "nt" else "pick")
            subprocess.run(["blood", "build", "--release", "probe.main", "--opt", "3",
                            "-o", program], cwd=root, check=True, timeout=180)
            data = subprocess.check_output([program], cwd=root, timeout=30)
            self.assertEqual(list(map(int, data.split())), list(panel_grid()))


@unittest.skipUnless(os.name=="posix" and shutil.which("cc"), "requires a C17 compiler")
class BinaryDepthTests(unittest.TestCase):
    def test_ray_box_intersections(self):
        with tempfile.TemporaryDirectory() as work:
            lib = Path(work) / "pick.so"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-O2", "-shared", "-fPIC", "-I", NATIVE,
                            "-x", "c", "-", "-o", lib, "-lm"],
                           input=HARNESS, text=True, timeout=30, check=True)
            pick = c.CDLL(str(lib)).pick
            pick.restype = c.c_uint64
            pick.argtypes = [c.POINTER(Face), c.c_size_t, c.c_double, c.c_double,
                             c.c_double, c.c_uint]
            # The same rational yaw pair is projected by Blood when available.
            panels = [Box((0, 0, 11), (4, 3, 0.25), sign * math.asin(0.6), 0)
                      for sign in (-1, 1)]
            faces = [f for i, box in enumerate(panels) for f in box.project(i)]
            array = (Face * len(faces))(*faces)
            for i, expected in enumerate(panel_grid()):
                row, col = divmod(i, 41)
                actual = pick(array, len(array), 1, 23.25+13.25+15*col, 16.75+11.75+15*row, 0)
                self.assertEqual(0 if actual == MISS else actual+1, expected, (row, col))
            # Both front surfaces can win at different pixels of the overlap.
            self.check_scene(pick, (Box((0, 0, 11), (7, 3, 0.4), 0.68, 0.12),
                                    Box((0, 0, 11), (7, 3, 0.4), -0.61, -0.2)), {0, 1})
            # The inner box becomes pickable when the outer box is locked.
            self.check_scene(pick, (Box((0, 0, 11), (4, 3, 4), -0.27, 0.24),
                                    Box((0, 0, 11), (2, 1, 1), 0.7, -0.51)), {0})

            # Reproject at three successive camera poses. The second move
            # is a free wheel along the center ray, not a 2D screen scale.
            for eye_x, forward in ((0, 0), (-1.28, 0), (-1.28, 0.2)):
                pair = (Box((-eye_x, 0, 8-forward), (0.5, 0.5, 0.5), 0, 0),
                        Box((-eye_x, 0, 24-forward), (0.5, 0.5, 0.5), 0, 0))
                faces = [f for i, box in enumerate(pair) for f in box.project(i)]
                array = (Face * len(faces))(*faces)
                for col in range(640):
                    x = col + 0.25
                    ray = ((x-320)/FOCAL, 0, 1)
                    for mask in (0, 1, 2):
                        hits = [(box.entry(ray), i) for i, box in enumerate(pair)
                                if not mask & (1 << i)]
                        depth, index = min(hits)
                        actual = pick(array, len(array), 1, 23.25+x, 16.75+240, mask)
                        self.assertEqual(actual, index if math.isfinite(depth) else MISS,
                                         (eye_x, forward, x, mask))

    def check_scene(self, pick, boxes, expected_winners):
        faces = [f for i, box in enumerate(boxes) for f in box.project(i)]
        array = Face * len(faces)
        orders = (array(*faces), array(*reversed(faces)))
        winners = set()
        for row in range(31):
            for col in range(41):
                # Offset the grid to avoid exact ties and silhouette edges.
                x, y = 13.25 + 15*col, 11.75 + 15*row
                ray = ((x-320)/FOCAL, (240-y)/FOCAL, 1)
                depths = [box.entry(ray) for box in boxes]
                if all(map(math.isfinite, depths)):
                    winners.add(depths.index(min(depths)))
                for mask in range(4):
                    hits = [(t, i) for i, t in enumerate(depths)
                            if math.isfinite(t) and not mask & (1 << i)]
                    expected = min(hits)[1] if hits else MISS
                    for order in orders:
                        for zoom in (0.625, 1.75):
                            actual = pick(order, len(order), zoom, 23.25+x*zoom, 16.75+y*zoom, mask)
                            self.assertEqual(actual, expected, (x, y, depths, mask, zoom))
        self.assertEqual(winners, expected_winners)


if __name__ == "__main__":
    unittest.main()
