# SPDX-License-Identifier: GPL-3.0-only
"""CLI checks for ScultaBlood CSG, import, UVs and Roblox budgets."""
from pathlib import Path
import json
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "sculta-blood"
UNION = """\
A = box(2,2,2) | color(0.8,0.3,0.2)
B = box(2,2,2) | move(1,0,0) | color(0.2,0.5,0.9)
C = union(A,B,res=16) | uv_box() | color(0.9,0.7,0.2)
"""
CUBE = """\
v 0 0 0
v 1 0 0
v 1 1 0
v 0 1 0
v 0 0 1
v 1 0 1
v 1 1 1
v 0 1 1
f 1 2 3 4
f 5 8 7 6
f 1 5 6 2
f 2 6 7 3
f 3 7 8 4
f 5 1 4 8
"""


@unittest.skipUnless(BIN.is_file(), "requires build/sculta-blood")
class ScultaPipelineTests(unittest.TestCase):
    def run_sculta(self, args, data=b"", cwd=None):
        return subprocess.run(
            [BIN, *args], input=data, capture_output=True, cwd=cwd, timeout=20
        )

    def test_csg_union_import_and_roblox_check(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp)
            evaluated = self.run_sculta(
                ["eval", "--strict", "--scene", "--json", "--out", "model.glb,model.obj"],
                UNION.encode(),
                cwd=dest,
            )
            self.assertEqual(evaluated.returncode, 0, evaluated.stderr)
            report = json.loads(evaluated.stdout)
            self.assertTrue(report["ok"])
            self.assertGreater(report["parts"]["C"]["size"][0], 2.5)
            self.assertTrue((dest / "model.glb").is_file())
            obj = (dest / "model.obj").read_text()
            self.assertIn("vt ", obj)
            imported = self.run_sculta(["import", "model.obj", "--json"], cwd=dest)
            self.assertEqual(imported.returncode, 0, imported.stderr)
            self.assertTrue(json.loads(imported.stdout)["ok"])
            checked = self.run_sculta(
                ["check", "model.obj", "--json", "--kind", "meshpart"], cwd=dest
            )
            self.assertEqual(checked.returncode, 0, checked.stderr)
            budget = json.loads(checked.stdout)
            self.assertEqual(budget["limit"], 20000)
            self.assertLessEqual(budget["tris"], 20000)
            preview = self.run_sculta(
                ["render", "--strict", "--view", "iso", "--size", "256", "--out", "preview.png"],
                UNION.encode(),
                cwd=dest,
            )
            self.assertEqual(preview.returncode, 0, preview.stderr)
            self.assertEqual((dest / "preview.png").read_bytes()[:8], b"\x89PNG\r\n\x1a\n")

    def test_import_cube_and_accessory_limit(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp)
            (dest / "cube.obj").write_text(CUBE)
            imported = self.run_sculta(["import", "cube.obj", "--json", "--out", "cube.glb"], cwd=dest)
            self.assertEqual(imported.returncode, 0, imported.stderr)
            self.assertEqual(json.loads(imported.stdout)["tris"], 12)
            checked = self.run_sculta(
                ["check", "cube.glb", "--json", "--kind", "accessory"], cwd=dest
            )
            self.assertEqual(checked.returncode, 0, checked.stderr)
            self.assertEqual(json.loads(checked.stdout)["limit"], 4000)

    def test_no_fs_rejects_language_import(self):
        refused = self.run_sculta(
            ["eval", "--strict", "--no-fs", "--json"],
            b'Body = import("cube.obj")\n',
        )
        self.assertNotEqual(refused.returncode, 0)


if __name__ == "__main__":
    unittest.main()
