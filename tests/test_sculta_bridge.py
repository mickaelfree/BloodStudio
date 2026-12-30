# SPDX-License-Identifier: GPL-3.0-only
"""End-to-end tests for the native Sculta subset and Roblox block conversion."""

import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build"


@unittest.skipUnless(
    sys.platform == "linux"
    and (BIN / "sculta-blood").is_file()
    and (BIN / "bloodstudio").is_file(),
    "requires both optimized Blood binaries",
)
class ScultaBridgeTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.dest = Path(temp.name) / "Scène de test"

    def run_bridge(self, src, *args, ok=True):
        p = subprocess.run(
            [sys.executable, "-I", "-B", ROOT / "bridge/generate.py", "--out", self.dest, *args],
            cwd=ROOT,
            input=src,
            check=False,
            capture_output=True,
            timeout=30,
        )
        self.assertEqual(p.returncode == 0, ok, p.stderr[:600])
        self.assertNotIn(b"Traceback", p.stderr)
        if not ok:
            return
        report = json.loads((self.dest / "manifest.json").read_bytes())
        self.assertEqual(report["round_trip"], "byte-identical")
        self.assertEqual(
            set(report["sha256"]),
            {
                "model.glb",
                "model.obj",
                "model.sculta",
                "model.scene",
                "preview.png",
                "scene.rbxlx",
                "evaluation.json",
            },
        )
        for file, digest in report["sha256"].items():
            self.assertEqual(hashlib.sha256((self.dest / file).read_bytes()).hexdigest(), digest)
        self.assertEqual((self.dest / "model.glb").read_bytes()[:4], b"glTF")
        png = (self.dest / "preview.png").read_bytes()
        self.assertEqual(png[:8], b"\x89PNG\r\n\x1a\n")
        self.assertEqual(struct.unpack_from(">II", png, 16), (768, 768))
        xml = ET.parse(self.dest / "scene.rbxlx")
        self.assertEqual(len(xml.findall('.//Item[@class="Part"]')), report["parts"])
        self.assertIsNone(xml.find(".//ProtectedString"))
        return report

    def test_scale_axes_and_color(self):
        m = self.run_bridge(
            b"Led=box(2,3,4,at=(1,2,3)) | color(1,0,0)",
            "--scale",
            "2",
            "--x",
            "7",
            "--y",
            "9",
            "--z",
            "-2",
        )
        self.assertEqual(
            (self.dest / "model.scene").read_text().split(),
            ["add", "Led", "9", "15", "-6", "4", "8", "6", "paint", "16711680"],
        )
        self.assertEqual(m["parts"], 1)
        self.assertEqual(m["approximated"], [])

    def test_quay_complete(self):
        src = ROOT / "examples/quai.sculta"
        before = src.read_bytes()
        m = self.run_bridge(b"", src)
        self.assertEqual(m["parts"], 10)
        self.assertEqual(m["objects"], 10)
        self.assertEqual(m["approximated"], [])
        self.assertEqual((self.dest / "model.sculta").read_bytes(), before)
        self.assertEqual(src.read_bytes(), before)

    def test_curves_flagged(self):
        m = self.run_bridge(b"", "examples/balise.sculta")
        self.assertEqual(m["approximated"], ["Couronne", "Flotteur"])
        self.assertEqual((m["objects"], m["parts"]), (4, 20))

    @unittest.skipUnless(
        os.environ.get("SCULTA_RUSTUDIO"), "set SCULTA_RUSTUDIO to the Rustudio binary"
    )
    def test_offline_rustudio_export(self):
        # Both inputs are shipped geometry only. No Play, plugins, scripts or external projects.
        sys.path.insert(0, str(ROOT / "studio/inspect"))
        try:
            from check_hierarchy import build
        finally:
            sys.path.pop(0)
        home = self.dest.parent
        probe = build(home)
        runner = Path(os.environ["SCULTA_RUSTUDIO"]).resolve(strict=True)
        env = {k: os.environ[k] for k in ("PATH", "RUSTUDIO_API_DUMP") if k in os.environ}
        env.update(
            HOME=str(home),
            RUSTUDIO_OFFLINE="1",
            RUSTUDIO_NO_NETWORK="1",
            RUSTUDIO_NO_STUDIO_FETCH="1",
            RUSTUDIO_NO_UPDATE_CHECK="1",
            RUSTUDIO_DETERMINISTIC="1",
            RUSTUDIO_NO_AUTO_TELEMETRY="1",
        )
        for model, count in (("quai", 10), ("balise", 20)):
            self.dest = home / (model + "-input")
            self.run_bridge(b"", ROOT / "examples" / (model + ".sculta"))
            place = self.dest / "scene.rbxlx"
            before = place.read_bytes()
            subprocess.run(
                [
                    runner,
                    "--export-project",
                    model,
                    place,
                    "--no-sourcemap",
                    "--containers",
                    "Workspace",
                    "--no-plugins",
                    "--no-addons",
                ],
                cwd=home,
                env=env,
                check=True,
                capture_output=True,
                timeout=60,
            )
            self.assertEqual(place.read_bytes(), before)
            parts = ET.fromstring(before).findall('.//Item[@class="Part"]/Properties')
            exported = home / model / "src/Workspace"
            self.assertEqual(len(parts), count)
            self.assertEqual(len(list(exported.glob("*.rbxm"))), count)
            for part in parts:
                name = part.findtext('string[@name="Name"]')
                binary = exported / (name + ".rbxm")
                (row,) = json.loads(subprocess.check_output([probe, binary], timeout=10))
                self.assertEqual(
                    (row["name"], row["class_name"], row["anchored"]), (name, "Part", 1)
                )
                self.assertFalse(row["has_source"])
                frame = row["cframe"]
                for axis in "xyz":
                    for tag, values in (
                        ("Vector3", row["size"]),
                        ("CoordinateFrame", frame["position"]),
                    ):
                        expected = float(part.findtext(tag + "/" + axis.upper()))
                        self.assertEqual(
                            struct.pack("<f", expected), struct.pack("<f", values[axis])
                        )
                    for direction, which in zip(("right", "up", "back"), "xyz", strict=True):
                        self.assertEqual(frame[direction][axis], int(axis == which))

    def test_no_replace(self):
        self.dest.mkdir()
        target = self.dest / "scene.rbxlx"
        target.write_bytes(b"protected")
        for src in (b"box(2,3,4)", b"box(0,0,0)", b"\0", b"\xff"):
            self.run_bridge(src, ok=False)
            self.assertEqual(target.read_bytes(), b"protected")
            self.assertEqual(list(self.dest.iterdir()), [target])

    def test_failed_source_leaves_no_files(self):
        for src in (
            b"",
            b"bad=box(-1,1,1)",
            b"\x00",
            b"\xff",
            b"x" * 262145,
            b'p=load("ref.glb")',
            b"box(3000, 3, 3)",
        ):
            with self.subTest(sample=src[:20]):
                self.run_bridge(src, ok=False)
                self.assertFalse(self.dest.exists() and list(self.dest.iterdir()))

    def test_bad_arguments(self):
        for opt, arg in [
            ("--scale", "nan"),
            ("--scale", "inf"),
            ("--scale", "0"),
            ("--scale", "-1"),
            ("--resolution", "65"),
            ("--z", "1e8"),
        ]:
            self.run_bridge(b"box(1,2,3)", opt, arg, ok=False)
            self.assertFalse(self.dest.exists() and list(self.dest.iterdir()))

    def test_no_symlinks(self):
        source = self.dest.parent / "input.sculta"
        source.symlink_to(ROOT / "examples/quai.sculta")
        self.run_bridge(b"", source, ok=False)
        self.assertFalse(self.dest.exists())
        folder = self.dest.parent / "protected"
        folder.mkdir()
        self.dest.symlink_to(folder, target_is_directory=True)
        self.run_bridge(b"box(1,2,3)", ok=False)
        self.assertEqual(list(folder.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
