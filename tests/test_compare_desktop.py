# SPDX-License-Identifier: GPL-3.0-only
"""Check zone boundaries and report privacy with synthetic PNG fixture bytes."""
from importlib.util import find_spec
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

if find_spec("PIL"):
    from tools.compare_desktop import BOXES, SIZE, compare

SCRIPT = Path(__file__).resolve().parents[1] / "tools/compare_desktop.py"


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))


def fixture(path, width=1360, height=781, changes=(), fill=bytes(3)):
    stride = 1 + width * len(fill)
    data = bytearray((b"\x00" + fill * width) * height)
    for x, y, color in changes:
        start = y * stride + 1 + x * len(fill)
        data[start:start + len(fill)] = color
    header = struct.pack(">IIBBBBB", width, height, 8, 2 if len(fill) == 3 else 6, 0, 0, 0)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"tEXt", b"Comment\x00private-metadata")
                     + chunk(b"IDAT", zlib.compress(data)) + chunk(b"IEND", b""))


@unittest.skipUnless(find_spec("PIL"), "Pillow is required for desktop screenshot comparisons")
class DesktopComparison(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.ref = Path(temp.name) / "private-reference.png"
        self.other = Path(temp.name) / "private-capture.png"
        fixture(self.ref)

    def cli(self, *args):
        return subprocess.run([sys.executable, "-B", SCRIPT, self.ref, self.other, *args],
                              capture_output=True, text=True, timeout=10)

    def test_exact_rgb_and_private_metadata(self):
        fixture(self.other, fill=bytes([0, 0, 0, 255]))
        result = self.cli()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("private", result.stdout)
        self.assertNotIn(str(self.ref.parent), result.stdout)
        report = json.loads(result.stdout)
        self.assertEqual(report["global"]["identical_pct"], 100)
        self.assertEqual(report["global"]["mae_rgb"], 0)
        self.assertEqual(sum(r["pixels"] for r in report["regions"].values()), 1360 * 781)

    def test_regions_partition_reference_at_panel_edges(self):
        self.assertEqual(len(BOXES), 9)
        for y in range(SIZE[1]):
            spans = sorted((x1, x2) for x1, top, x2, bottom in BOXES.values() if top <= y < bottom)
            self.assertEqual(spans[0][0], 0)
            self.assertEqual(spans[-1][1], SIZE[0])
            self.assertTrue(all(a[1] == b[0] for a, b in zip(spans, spans[1:])))
        changes = [(272, 125, b"\xff\0\0"), (273, 606, b"\0\xff\0"),
                   (1099, 607, b"\0\0\xff"), (1100, 415, b"\xff\xff\0"),
                   (1100, 416, b"\xff\xff\xff"), (1359, 780, b"\0\xff\xff")]
        fixture(self.other, changes=changes)
        report = compare(self.ref, self.other)
        metrics = report["global"]
        self.assertEqual(metrics["identical_pixels"], 1360 * 781 - 6)
        self.assertAlmostEqual(metrics["mae_rgb"], 10 * 255 / (3 * 1360 * 781))
        for zone, data in report["regions"].items():
            changed = 0 if zone in ("menu", "test_bar", "ribbon") else 1
            self.assertEqual(data["pixels"] - data["identical_pixels"], changed, zone)

    def test_maximum_error_and_no_overwrite(self):
        fixture(self.other, fill=b"\xff\xff\xff")
        output = self.ref.with_suffix(".json")
        self.assertEqual(self.cli("--output", output).returncode, 0)
        saved = output.read_bytes()
        self.assertEqual(json.loads(saved)["global"]["mae_rgb"], 255)
        self.assertEqual(json.loads(saved)["global"]["identical_pct"], 0)
        self.assertNotEqual(self.cli("--output", output).returncode, 0)
        self.assertEqual(saved, output.read_bytes())

    def test_wrong_dimensions_and_unreadable_input(self):
        for size in [(1359, 781), (1360, 782)]:
            fixture(self.other, *size)
            result = self.cli()
            self.assertEqual(result.returncode, 2)
            self.assertNotIn("private", result.stderr)
            self.assertEqual(result.stdout, "")
        self.other.unlink()
        self.assertNotIn(str(self.other), self.cli().stderr)


if __name__ == "__main__":
    unittest.main()
