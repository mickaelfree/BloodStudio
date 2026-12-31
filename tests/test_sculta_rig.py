# SPDX-License-Identifier: GPL-3.0-only
"""CLI checks for ScultaBlood skeletons, weights, clips, LODs and animated glTF."""
from pathlib import Path
import json
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "sculta-blood"
VALIDATOR = ROOT / "tools" / "validate_gltf.mjs"


def glb_json(path):
    data = path.read_bytes()
    magic, version, length = struct.unpack_from("<4sII", data, 0)
    if magic != b"glTF" or version != 2 or length != len(data):
        raise AssertionError("not a GLB 2.0 file")
    json_len = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20:20 + json_len])


@unittest.skipUnless(BIN.is_file(), "requires build/sculta-blood")
class ScultaRigTests(unittest.TestCase):
    def run_sculta(self, args, cwd=None):
        return subprocess.run(
            [BIN, *args], capture_output=True, cwd=cwd, timeout=30, text=True
        )

    def test_templates_export_skinned_animated_gltf(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp)
            for kind in ("biped", "quadruped", "walker"):
                out = dest / f"{kind}.glb"
                result = self.run_sculta(
                    ["rig", kind, "--json", "--lods", "--out", str(out)], cwd=dest
                )
                self.assertEqual(result.returncode, 0, result.stderr)
                report = json.loads(result.stdout)
                self.assertTrue(report["ok"])
                self.assertGreaterEqual(len(report["bones"]), 16)
                self.assertEqual(len(report["lods"]), 3)
                self.assertGreaterEqual(report["lods"][0]["tris"], report["lods"][2]["tris"])
                self.assertEqual(
                    set(report["clips"]),
                    {"walk", "run", "jump", "fall", "grab", "down"},
                )
                self.assertTrue(report["attachments"])
                doc = glb_json(out)
                self.assertEqual(len(doc["skins"]), 1)
                self.assertEqual(len(doc["skins"][0]["joints"]), len(report["bones"]))
                self.assertEqual(len(doc["animations"]), 6)
                attrs = doc["meshes"][0]["primitives"][0]["attributes"]
                self.assertIn("JOINTS_0", attrs)
                self.assertIn("WEIGHTS_0", attrs)
                self.assertTrue(any(anim.get("samplers") for anim in doc["animations"]))
                if VALIDATOR.is_file():
                    checked = subprocess.run(
                        ["node", str(VALIDATOR), str(out)],
                        capture_output=True, text=True, timeout=30,
                    )
                    payload = json.loads(checked.stdout or "{}")
                    if not payload.get("skipped"):
                        self.assertEqual(checked.returncode, 0, checked.stdout + checked.stderr)
                        self.assertEqual(payload.get("errors"), 0)

    def test_manual_override_and_preview(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp)
            auto = self.run_sculta(["weights", "biped", "--json"], cwd=dest)
            self.assertEqual(auto.returncode, 0, auto.stderr)
            weights = json.loads(auto.stdout)
            self.assertTrue(weights["ok"])
            self.assertGreater(weights["verts"], 0)
            overridden = self.run_sculta(
                ["weights", "biped", "--json", "--override", "0 head 1"], cwd=dest
            )
            self.assertEqual(overridden.returncode, 0, overridden.stderr)
            first = json.loads(overridden.stdout)["weights"][0]["influences"]
            self.assertEqual(first[0]["bone"], "head")
            self.assertAlmostEqual(first[0]["w"], 1.0)
            preview = self.run_sculta(
                ["animate", "walker", "--json", "--clip", "walk", "--time", "0.3",
                 "--preview", "walk.png", "--size", "128"],
                cwd=dest,
            )
            self.assertEqual(preview.returncode, 0, preview.stderr)
            self.assertEqual((dest / "walk.png").read_bytes()[:8], b"\x89PNG\r\n\x1a\n")

    def test_custom_rig_document(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp)
            (dest / "hero.rig").write_text(
                "kind biped\n"
                "bone root - 0 0 0 0 0 0.2\n"
                "bone hips root 0 0 0.9 0 0 1.0\n"
                "attach weapon_r hips 0.1 0 0\n"
                "override 0 hips 1\n"
                "clip walk\n"
                "clip grab\n"
            )
            result = self.run_sculta(
                ["rig", "hero.rig", "--json", "--out", "hero.glb"], cwd=dest
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            report = json.loads(result.stdout)
            self.assertEqual(len(report["bones"]), 2)
            self.assertEqual(report["attachments"][0]["name"], "weapon_r")
            self.assertEqual(set(report["clips"]), {"walk", "grab"})


if __name__ == "__main__":
    unittest.main()
