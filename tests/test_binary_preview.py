# SPDX-License-Identifier: GPL-3.0-only
"""Offline binary preview contract. Only generated RBXL bytes enter the editor."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "studio" / "inspect"))
try:
    from check_hierarchy import expected
    from check_typed import LOCK_FAULTS, OPAQUE, TRANSPARENCY_FAULTS, check_fixture, fixture, vectors
finally:
    sys.path.pop(0)


class BinaryPreviewTests(unittest.TestCase):
    def test_explorer_and_projected_parts(self):
        data = fixture()
        self.assertIn(OPAQUE, data)
        rows = expected(data, None)
        # Includes sibling order, raw sizes, local axes, flags and script bytes.
        check_fixture(rows)
        self.assertEqual([(r["class_name"], r["depth"]) for r in rows], [
            ("Workspace", 0), ("Folder", 1), ("Part", 2), ("Part", 2),
            ("ServerScriptService", 0), ("Script", 1),
        ])
        self.assertEqual([i for i, r in enumerate(rows) if r["has_source"]], [5])
        self.assertEqual(rows[5]["source"], '-- Épreuve de lecture\nprint("Harbor")\n')
        # Projected faces carry Explorer indices, not referents or INST offsets.
        # Transform all eight corners independently to catch swapped local axes.
        bounds = {}
        for index, row in enumerate(rows):
            cf, size = row["cframe"], row["size"]
            if not cf or not size:
                continue
            axes = list(zip(("right", "up", "back"), "xyz"))
            corners = [tuple(cf["position"][w] + sum(
                cf[axis][w] * size[local] * (0.5 if mask & (1 << i) else -0.5)
                for i, (axis, local) in enumerate(axes)) for w in "xyz")
                for mask in range(8)]
            bounds[index] = tuple((min(coords), max(coords)) for coords in zip(*corners))
        self.assertEqual(bounds, {
            2: ((3.25, 4.75), (0.5, 5.5), (-1, 1)),
            3: ((-6, 6), (-0.5, 0.5), (-4, 4)),
        })

    def test_crossing_geometry(self):
        data = fixture(crossing=True, locked=(0, 0), transparency=(0, 0))
        beacon, deck = expected(data, None)[2:4]
        self.assertEqual((beacon["referent"], deck["referent"]), (22, 11))
        for row, slope in ((beacon, 0.6), (deck, -0.6)):
            self.assertAlmostEqual(row["cframe"]["back"]["x"], slope)
            self.assertAlmostEqual(row["cframe"]["right"]["z"], -slope)
            self.assertEqual(row["size"], dict(x=8, y=6, z=0.5))
            self.assertEqual(row["cframe"]["position"], dict(x=0, y=0, z=0))
            self.assertEqual((row["transparency"], row["locked"]), (0, 0))

    def test_invalid_flag(self):
        with self.assertRaisesRegex(ValueError, "Boolean"):
            expected(fixture("bool"), None)

    @unittest.skipUnless(sys.platform == "linux" and os.environ.get("BLOODSTUDIO_PREVIEW_TEST") == "1",
                         "requires the rebuilt Linux editor and BLOODSTUDIO_PREVIEW_TEST=1")
    def test_native_preview(self):
        display = Path(os.environ["BLOODSTUDIO_TEST_DISPLAY"]).resolve(strict=True)
        executable = (ROOT / "build" / "BloodStudio").resolve(strict=True)
        from test_binary_attachments import attachment_fixture
        from test_binary_pivots import pivot_fixture
        variants = {
            "pivot": {},
            "attachment": {}, "posed": {},
            None: {},
            "wide-floor": {"locked": None},
            "crossing": {"crossing": True, "locked": (0, 0), "transparency": (0, 0)},
            "invisible": {"transparency": (0.25, 1.0)},
            "locked-front": {"locked": (0, 1)},
        }
        for fault in (*variants, "bool", "rgb-short", "rgb-long", "rgb-duplicate", "rgb-tag",
                      *TRANSPARENCY_FAULTS, *LOCK_FAULTS):
            with self.subTest(fault=fault), tempfile.TemporaryDirectory(prefix="Binary preview ") as tmp:
                home = Path(tmp)
                env = {k: os.environ[k] for k in ("PATH", "LD_LIBRARY_PATH") if k in os.environ}
                env.update(HOME=tmp, XDG_RUNTIME_DIR=tmp, LANG="C.UTF-8",
                           OFFSCREEN_DEBUG="1", G_DEBUG="fatal-criticals",
                           GSK_RENDERER="cairo", GTK_A11Y="none", GSETTINGS_BACKEND="memory")
                for key in ("CACHE", "CONFIG", "DATA", "STATE"):
                    env[f"XDG_{key}_HOME"] = str(home / key.lower())
                place = home / {"pivot": "Pivot.rbxm", "attachment": "Rig.rbxm", "posed": "Pose.rbxm",
                                "invisible": "Invisible.rbxl", "locked-front": "Locked.rbxl",
                                "crossing": "Crossing.rbxl", "wide-floor": "Wide.rbxl"}.get(fault, "Harbor.rbxl")
                wide = fault == "wide-floor"
                invalid = fault not in variants
                if fault == "pivot":
                    data = pivot_fixture()
                elif fault in ("attachment", "posed"):
                    data = attachment_fixture(posed=fault == "posed")
                else:
                    data = fixture(fault) if invalid else fixture(**variants[fault])
                if wide:
                    dims = vectors((12, 1, 8), (2, 5, 1.5))
                    self.assertEqual(data.count(dims), 1)
                    data = data.replace(dims, vectors((2048, 1, 1024), (2, 5, 1.5)))
                place.write_bytes(data)
                before = place.stat()
                result = subprocess.run([display, executable, "--self-test-binary", place],
                                        cwd=home, env=env, timeout=30, capture_output=True)
                self.assertEqual(place.read_bytes(), data)
                self.assertEqual(place.stat().st_ino, before.st_ino)
                self.assertEqual(place.stat().st_mtime_ns, before.st_mtime_ns)
                self.assertEqual(result.returncode, 1 if invalid else 0, result.stderr)
                if invalid:
                    self.assertNotIn(b"Binary preview passed", result.stdout)
                else:
                    self.assertIn(b"Binary preview passed", result.stdout.splitlines())
                    self.assertRegex(result.stderr, rb"Shm buffers committed: [1-9]")


if __name__ == "__main__":
    unittest.main()
