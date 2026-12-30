# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the selected attachment overlay on an offscreen Cairo surface."""
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile
import unittest

NATIVE = Path(__file__).resolve().parents[1] / "studio/native"


class AttachmentAxesTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc") and shutil.which("pkg-config"), "requires cc and pkg-config")
    def test_attachment_pixels(self):
        if subprocess.run(["pkg-config", "--exists", "cairo"]).returncode:
            self.skipTest("Cairo development files unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", "cairo"], text=True)
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "attachment_axes"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-O2",
                            "-I", NATIVE, Path(__file__).with_name("attachment_axes_test.c"),
                            *shlex.split(flags), "-o", exe], check=True, timeout=30)
            subprocess.run([exe], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
