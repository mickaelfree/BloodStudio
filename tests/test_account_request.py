# SPDX-License-Identifier: GPL-3.0-only
"""Verify the native OAuth authorization URL locally without launching a browser."""
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires the Linux editor build tools")
class AccountRequestTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if subprocess.run(["pkg-config", "--exists", "gio-2.0"]).returncode:
            raise unittest.SkipTest("requires GIO")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", "gio-2.0"], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.program = Path(work.name) / "account-request"
        src = ROOT / "studio/native"
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", "-O2",
                        "-I", src, src / "account_request.c", ROOT / "tests/account_request_mock.c",
                        "-Wl,--wrap=getrandom", *shlex.split(flags), "-o", cls.program], check=True)

    def test_numeric_client_id(self):
        subprocess.run([self.program, "ids"], check=True, timeout=5)

    def test_rfc_7636_vector_and_authorization_url(self):
        subprocess.run([self.program, "example"], check=True, timeout=5)

    def test_randomness_failure(self):
        subprocess.run([self.program, "failure"], check=True, timeout=5)

    def test_fresh_state_and_verifier(self):
        subprocess.run([self.program, "fresh"], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
