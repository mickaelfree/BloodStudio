# SPDX-License-Identifier: GPL-3.0-only
"""Tests indépendants du moteur. Exécuter python3 -m unittest discover -s tests."""

import sys
import tempfile
import unittest
from itertools import combinations, pairwise
from math import prod
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from bridge.voxel import boxes


def prism(points, name="socle", z0=0, z1=2, base=1, split=False):
    """Prisme fermé avec deux faces polygonales et des côtés quadrangulaires."""
    out = [f"o {name}"]
    for z in (z0, z1):
        for x, y in points:
            out.append(f"v {x} {y} {z}")
    n = len(points)
    bottom = list(range(base, base + n))
    top = [v + n for v in bottom]
    faces = [bottom[::-1], top]
    for i, j in zip(bottom, bottom[1:] + bottom[:1]):
        faces.append([i, j, j + n, i + n])
    for face in faces:
        chunks = [[face[0], a, b] for a, b in pairwise(face[1:])] if split else [face]
        for c in chunks:
            out.append("f " + " ".join(map(str, c)))
    return "\n".join(out) + "\n"


RECT = [(2, 1), (6, 1), (6, 3), (2, 3)]
CUBE = prism(RECT)
L = [(0, 0), (3, 0), (3, 1), (1, 1), (1, 3), (0, 3)]


def inside(geometry, p):
    return any(
        all(abs(c - x) < s * 0.5 for c, s, x in zip(centre, size, p))
        for _, centre, size in geometry
    )


class VoxelTests(unittest.TestCase):
    def load(self, obj, **kwargs):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "scene.obj"
            path.write_text(obj, encoding="utf-8")
            return boxes(path, **kwargs)

    def test_exact_box_is_independent_of_resolution(self):
        for split in (False, True):
            obj = prism(RECT, name="cadre_42", z0=-2, z1=5, split=split)
            self.assertEqual(
                self.load(obj, resolution=1),
                ([("cadre_42", (4.0, 2.0, 1.5), (4.0, 2.0, 7.0))], set()),
            )

    def test_scene_with_global_indices_and_negative_references(self):
        other = prism(L, name="coude", base=-12)
        obj = CUBE + other
        pieces, approx = self.load(obj, resolution=12)
        self.assertEqual(approx, {"coude"})
        self.assertEqual([p[0] for p in pieces], ["socle", "coude", "coude"])
        self.assertEqual(pieces[0], ("socle", (4.0, 2.0, 1.0), (4.0, 2.0, 2.0)))

    def test_concave_cap_intersections_merge_without_filling_notch(self):
        # The polygon fan starts outside the kernel and overlaps itself.
        poly = L[2:] + L[:2]
        pieces, approx = self.load(prism(poly), resolution=12)
        self.assertEqual(approx, {"socle"})
        self.assertEqual(len(pieces), 2)
        self.assertAlmostEqual(sum(prod(p[2]) for p in pieces), 10)
        self.assertFalse(inside(pieces, (2, 2, 1)))
        self.assertTrue(inside(pieces, (0.5, 2, 1)))

    def test_cavity_and_z_runs(self):
        inner = prism([(3, 1.5), (5, 1.5), (5, 2.5), (3, 2.5)], base=9, z0=0.5, z1=1.5)
        obj = CUBE + inner.split("\n", 1)[1]
        pieces, approx = self.load(obj, resolution=16)
        self.assertEqual(approx, {"socle"})
        self.assertFalse(inside(pieces, (4, 2, 1)))
        self.assertTrue(inside(pieces, (4, 2, 1.7)))
        self.assertAlmostEqual(sum(prod(p[2]) for p in pieces), 14.0)
        for (_, c, a), (_, d, b) in combinations(pieces, 2):
            self.assertTrue(any(abs(x - y) >= (w + h) * 0.5 for x, y, w, h in zip(c, d, a, b)))

    def test_rotated_square_is_not_an_exact_box(self):
        obj = prism([(0, 1), (1, 0), (2, 1), (1, 2)], "diamond")
        pieces, approx = self.load(obj, resolution=16)
        self.assertEqual(approx, {"diamond"})
        self.assertTrue(inside(pieces, (1.01, 1.01, 1)))
        self.assertFalse(inside(pieces, (0.05, 0.05, 1)))
        self.assertAlmostEqual(sum(prod(p[2]) for p in pieces), 4.0)

    def test_slope_and_fully_filled_interior(self):
        obj = prism([(0, 0), (2, 0), (0, 2)])

        # Swap X and Z to ensure that the top varies with X.
        def swap(line):
            if line.startswith("v "):
                _, x, y, z = line.split()
                return f"v {z} {y} {x}"
            return line

        pieces, _ = self.load("\n".join(swap(line) for line in obj.splitlines()), resolution=12)
        self.assertTrue(inside(pieces, (0.3, 0.3, 1.2)))
        self.assertFalse(inside(pieces, (0.3, 1.6, 1.2)))

    def test_invalid_input_limits_and_budget(self):
        for obj in (
            "",
            "v 0 0 0",
            CUBE.replace("v 2", "v nan", 1),
            CUBE.replace("v 2", "v 1e99", 1),
            CUBE.replace("f 4", "f 0", 1),
            CUBE.replace("f 4", "f 91", 1),
            CUBE.rsplit("f ", 1)[0],
            "o " + "x" * 200000 + "\n" + CUBE,
        ):
            with self.assertRaises(ValueError):
                self.load(obj)
        for kwargs in (
            {"resolution": -5},
            {"resolution": 100000},
            {"resolution": 3.1},
            {"max_parts": 0},
            {"max_parts": 1},
            {"max_parts": 100000},
        ):
            with self.assertRaises(ValueError):
                self.load(prism(L), **kwargs)


if __name__ == "__main__":
    unittest.main()
