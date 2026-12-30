# SPDX-License-Identifier: GPL-3.0-only
"""Public metadata only. Link wrappers intercept every curl transfer."""
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

PACKAGES = ["gio-2.0", "libcurl >= 7.85", "jansson >= 2.10"]
SOURCE = Path(__file__).with_name("wardrobe_api_mock.c")


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires Linux and native build tools")
class WardrobeApiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if subprocess.run(["pkg-config", "--exists", *PACKAGES]).returncode:
            raise unittest.SkipTest("optional desktop account dependencies unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *PACKAGES], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.test = Path(work.name) / "wardrobe_api_mock"
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-O2", "-std=c17", str(SOURCE),
                        "-Wl,--wrap=curl_easy_perform", "-Wl,--wrap=curl_easy_setopt",
                        "-Wl,--wrap=curl_easy_getinfo", *shlex.split(flags), "-o", cls.test], check=True)

    def test_public_avatar_and_escaped_search(self):
        subprocess.run([self.test, "success"], check=True, timeout=5)

    def test_invalid_queries_never_leave_the_editor(self):
        subprocess.run([self.test, "unsafe"], check=True, timeout=5)

    def test_transport_limits_and_cancellation(self):
        subprocess.run([self.test, "network"], check=True, timeout=5)

    def test_partial_and_malformed_data(self):
        subprocess.run([self.test, "data"], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
