# SPDX-License-Identifier: GPL-3.0-only
"""Acceptance checks for the sampler. These tests produce no performance results."""
import os
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
try:
    from measure_native import pivot_input, verify_pivots
finally:
    sys.path.pop(0)


class BinaryMeasurementTests(unittest.TestCase):
    def test_require_exact_input_and_display(self):
        content = pivot_input()
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp) / "Pivot.rbxm"
            file.write_bytes(content)
            before = file.stat()
            ok = b"Binary preview passed\nShm buffers committed: 3\n"
            self.assertEqual(verify_pivots(file, before, content, ok, 0), 3)
            for log, helper in ((ok, 1), (b"", 0), (ok*2, 0), (ok.replace(b"3", b"0"), 0),
                                (ok.splitlines()[0], 0), (ok.splitlines()[1], 0)):
                with self.subTest(log=log, helper=helper), self.assertRaises(SystemExit):
                    verify_pivots(file, before, content, log, helper)
            with self.assertRaises(SystemExit):
                verify_pivots(file, before, content[:-1], ok, 0)
            os.utime(file, ns=(before.st_atime_ns, before.st_mtime_ns + 2000000000))
            with self.assertRaises(SystemExit):
                verify_pivots(file, before, content, ok, 0)
