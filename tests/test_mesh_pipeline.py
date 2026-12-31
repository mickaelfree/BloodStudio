# SPDX-License-Identifier: GPL-3.0-only
"""Tests for the optional headless Blender mesh pipeline."""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
PIPELINE = ROOT / "tools" / "mesh_pipeline.py"
CUBE_OBJ = """\
# tiny cube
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


def blender_available():
    return bool(shutil.which("blender") or shutil.which(__import__("os").environ.get("BLENDER", "")))


def run_pipeline(*args, timeout=150):
    return subprocess.run(
        [sys.executable, str(PIPELINE), *args],
        cwd=ROOT,
        capture_output=True,
        text=True,
        timeout=timeout,
        check=False,
    )


def parse_json(stdout):
    lines = [line.strip() for line in stdout.splitlines() if line.strip()]
    if not lines:
        raise AssertionError("no stdout")
    return json.loads(lines[-1])


class MeshPipelineTests(unittest.TestCase):
    def test_blender_status_reports_available_flag(self):
        proc = run_pipeline("blender-status")
        self.assertEqual(proc.returncode, 0, proc.stderr)
        report = parse_json(proc.stdout)
        self.assertTrue(report.get("ok"))
        self.assertIn("available", report)
        self.assertIsInstance(report["available"], bool)
        self.assertEqual(report["available"], blender_available())

    def test_skips_when_blender_absent(self):
        sys.path.insert(0, str(ROOT / "tools"))
        import io
        import mesh_pipeline

        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "cube.obj"
            dst = Path(tmp) / "cube.fbx"
            src.write_text(CUBE_OBJ, encoding="utf-8")
            buf = io.StringIO()
            with mock.patch.dict("os.environ", {"BLENDER": ""}, clear=False):
                with mock.patch.object(mesh_pipeline.shutil, "which", return_value=None):
                    with mock.patch.object(mesh_pipeline.sys, "stdout", buf):
                        code = mesh_pipeline.main(
                            ["blender", "--in", str(src), "--out", str(dst)]
                        )
        self.assertEqual(code, 0)
        self.assertFalse(dst.exists())
        report = json.loads(buf.getvalue().strip().splitlines()[-1])
        self.assertTrue(report.get("skipped"))

    def test_skip_json_when_blender_absent(self):
        sys.path.insert(0, str(ROOT / "tools"))
        import io
        import mesh_pipeline

        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "cube.obj"
            dst = Path(tmp) / "cube.obj"
            src.write_text(CUBE_OBJ, encoding="utf-8")
            buf = io.StringIO()
            with mock.patch.dict("os.environ", {"BLENDER": ""}, clear=False):
                with mock.patch.object(mesh_pipeline.shutil, "which", return_value=None):
                    with mock.patch.object(mesh_pipeline.sys, "stdout", buf):
                        code = mesh_pipeline.main(
                            ["blender", "--in", str(src), "--out", str(dst)]
                        )
        self.assertEqual(code, 0)
        report = json.loads(buf.getvalue().strip().splitlines()[-1])
        self.assertTrue(report.get("ok"))
        self.assertTrue(report.get("skipped"))
        self.assertEqual(report.get("reason"), "blender not installed")

    def test_missing_input_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            missing = Path(tmp) / "no-such-mesh.obj"
            dst = Path(tmp) / "out.obj"
            proc = run_pipeline(
                "blender", "--in", str(missing), "--out", str(dst)
            )
        if not blender_available():
            self.assertEqual(proc.returncode, 0, proc.stderr)
            report = parse_json(proc.stdout)
            self.assertTrue(report.get("skipped"))
            return
        self.assertNotEqual(proc.returncode, 0)
        report = parse_json(proc.stdout)
        self.assertFalse(report.get("ok"))
        self.assertIn("error", report)
        self.assertFalse(dst.exists())

    @unittest.skipUnless(blender_available(), "blender is not installed")
    def test_export_cube_obj_and_fbx(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "cube.obj"
            obj_out = Path(tmp) / "cube_out.obj"
            fbx_out = Path(tmp) / "cube_out.fbx"
            src.write_text(CUBE_OBJ, encoding="utf-8")
            obj_proc = run_pipeline(
                "blender",
                "--in",
                str(src),
                "--out",
                str(obj_out),
                "--cleanup",
            )
            self.assertEqual(obj_proc.returncode, 0, obj_proc.stderr + obj_proc.stdout)
            obj_report = parse_json(obj_proc.stdout)
            self.assertTrue(obj_report.get("ok"), obj_report)
            self.assertTrue(obj_out.is_file())
            self.assertLessEqual(obj_report["tris"], 12)
            self.assertGreater(obj_report["tris"], 0)

            fbx_proc = run_pipeline(
                "blender",
                "--in",
                str(src),
                "--out",
                str(fbx_out),
                "--cleanup",
            )
            self.assertEqual(fbx_proc.returncode, 0, fbx_proc.stderr + fbx_proc.stdout)
            fbx_report = parse_json(fbx_proc.stdout)
            self.assertTrue(fbx_report.get("ok"), fbx_report)
            self.assertTrue(fbx_out.is_file())
            self.assertLessEqual(fbx_report["tris"], 12)
            self.assertGreater(fbx_out.stat().st_size, 0)


if __name__ == "__main__":
    unittest.main()
