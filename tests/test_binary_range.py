# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the Explorer's range arithmetic independently of GTK."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "requires a C17 compiler")
class BinaryRangeTests(unittest.TestCase):
    def test_visible_range(self):
        harness = Path(__file__).resolve().with_name("binary_range_test.c")
        native = harness.parents[1] / "studio" / "native"
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "range"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-O2", "-I", native, harness, "-o", exe],
                           check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
