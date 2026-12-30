# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the native Roblox account exchange with synthetic replies only."""
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

PACKAGES = ["gio-2.0", "libcurl >= 7.85", "jansson >= 2.10"]
SOURCE = Path(__file__).with_name("account_transport_mock.c")


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires Linux and the native editor build tools")
class AccountTransportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if subprocess.run(["pkg-config", "--exists", *PACKAGES]).returncode:
            raise unittest.SkipTest("optional desktop account dependencies unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *PACKAGES], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.test = Path(work.name) / "account_transport_mock"
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", str(SOURCE),
                        "-Wl,--wrap=curl_easy_perform", "-Wl,--wrap=curl_easy_setopt",
                        "-Wl,--wrap=curl_easy_getinfo", "-Wl,--wrap=g_get_monotonic_time",
                        *shlex.split(flags), "-o", cls.test], check=True)

    def test_inputs(self):
        subprocess.run([self.test, "inputs"], check=True, timeout=5)

    def test_protocol_and_lifetime(self):
        subprocess.run([self.test, "success"], check=True, timeout=5)

    def test_network_errors_and_cancel(self):
        subprocess.run([self.test, "network"], check=True, timeout=5)

    def test_token_validation(self):
        subprocess.run([self.test, "tokens"], check=True, timeout=5)

    def test_identity_validation(self):
        subprocess.run([self.test, "identity"], check=True, timeout=5)


if __name__ == "__main__":
    unittest.main()
