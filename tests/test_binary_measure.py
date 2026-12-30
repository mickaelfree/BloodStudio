# SPDX-License-Identifier: GPL-3.0-only
"""Acceptance checks for the sampler. These tests produce no performance results."""
import os
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
try:
    from measure_native import binary_input, binary_trace, verify_binary
finally:
    sys.path.pop(0)


class BinaryMeasurementTests(unittest.TestCase):
    def test_separate_binary_traces(self):
        import hashlib
        self.assertIsNone(binary_trace(False, False))
        with self.assertRaises(SystemExit):
            binary_trace(True, True)
        name, data, _ = binary_trace(False, True)
        self.assertEqual(name, "Links.rbxm")
        self.assertEqual(hashlib.sha256(data).hexdigest(),
                         "faaae875e2980200560cff7f8edae5aba09382beb511f800c5521837b14741de")
        self.assertEqual(binary_trace(True, False)[:2], ("Pivot.rbxm", binary_input()))

    def test_require_exact_input_and_display(self):
        content = binary_input()
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp) / "Pivot.rbxm"
            file.write_bytes(content)
            before = file.stat()
            ok = b"Binary preview passed\nShm buffers committed: 3\n"
            self.assertEqual(verify_binary(file, before, content, ok, 0), 3)
            for log, helper in ((ok, 1), (b"", 0), (ok*2, 0), (ok.replace(b"3", b"0"), 0),
                                (b"Binary preview passed\n"+ok, 0), (ok.splitlines()[0], 0), (ok.splitlines()[1], 0)):
                with self.subTest(log=log, helper=helper), self.assertRaises(SystemExit):
                    verify_binary(file, before, content, log, helper)
            with self.assertRaises(SystemExit):
                verify_binary(file, before, content[:-1], ok, 0)
            os.utime(file, ns=(before.st_atime_ns, before.st_mtime_ns + 2000000000))
            with self.assertRaises(SystemExit):
                verify_binary(file, before, content, ok, 0)
