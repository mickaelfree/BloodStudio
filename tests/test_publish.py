# SPDX-License-Identifier: GPL-3.0-only
"""Test Roblox upload decisions with a mock and a link-time network guard."""
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

PACKAGES = ["gtk4 >= 4.10", "libcurl >= 7.85", "jansson >= 2.10"]
SOURCE = Path(__file__).with_name("publish_mock.c")


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires Linux and the native editor build tools")
class PublishTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if subprocess.run(["pkg-config", "--exists", *PACKAGES]).returncode:
            raise unittest.SkipTest("optional desktop publishing dependencies unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *PACKAGES], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.test = Path(work.name) / "publish_mock"
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", str(SOURCE),
                        "-Wl,--wrap=curl_easy_perform", "-Wl,--wrap=curl_mime_filename",
                        "-Wl,--wrap=curl_mime_type", "-Wl,--wrap=curl_mime_data",
                        *shlex.split(flags), "-o", cls.test],
                       check=True)

    def test_validation(self):
        subprocess.run([self.test, "validation"], check=True, timeout=5)

    def test_binary_inputs(self):
        subprocess.run([self.test, "binary"], check=True, timeout=5)

    def test_protocol(self):
        subprocess.run([self.test, "protocol"], check=True, timeout=5)

    @unittest.skipUnless(os.environ.get("BLOODSTUDIO_TEST_DISPLAY"),
                         "set BLOODSTUDIO_TEST_DISPLAY to a test display runner")
    def test_confirm_then_cancel(self):
        with tempfile.TemporaryDirectory() as work:
            env = dict(os.environ, XDG_RUNTIME_DIR=work, XDG_CACHE_HOME=work,
                       XDG_CONFIG_HOME=work, XDG_DATA_HOME=work)
            subprocess.run([os.environ["BLOODSTUDIO_TEST_DISPLAY"], self.test, "dialogs"],
                           env=env, check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
