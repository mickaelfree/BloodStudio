# SPDX-License-Identifier: GPL-3.0-only
"""Verify sign-in across the GTK menu, HTTP callback, PKCE and worker thread."""
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

SOURCE = Path(__file__).resolve().with_name("account_flow_mock.c")
NATIVE = SOURCE.parents[1] / "studio" / "native"
DISPLAY = os.environ.get("BLOODSTUDIO_TEST_DISPLAY")
PACKAGES = ["gtk4 >= 4.10", "libsoup-3.0 >= 3.2", "libcurl >= 7.85", "jansson >= 2.10"]
WRAPS = ["gtk_uri_launcher_launch", "gtk_uri_launcher_launch_finish",
         "curl_easy_setopt", "curl_easy_getinfo", "curl_easy_perform"]


@unittest.skipUnless(sys.platform == "linux" and DISPLAY and os.access(DISPLAY, os.X_OK)
                     and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires the Linux editor build tools and BLOODSTUDIO_TEST_DISPLAY")
class AccountFlowTests(unittest.TestCase):
    def test_browser_callback_profile_and_sign_out(self):
        if subprocess.run(["pkg-config", "--exists", *PACKAGES]).returncode:
            self.skipTest("optional desktop account dependencies unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *PACKAGES], text=True)
        with tempfile.TemporaryDirectory() as work:
            program = Path(work) / "account_flow_mock"
            subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", "-O2", SOURCE,
                            NATIVE / "account_request.c", NATIVE / "account_callback.c",
                            NATIVE / "account_transport.c", *(f"-Wl,--wrap={name}" for name in WRAPS),
                            *shlex.split(flags), "-o", program], check=True)
            home = Path(work) / "home"
            home.mkdir(mode=0o700)
            env = dict(os.environ, HOME=home, BS_ACCOUNT_TEST_HOME=home, XDG_RUNTIME_DIR=home,
                       XDG_CONFIG_HOME=home / "config", XDG_CACHE_HOME=home / "cache",
                       XDG_DATA_HOME=home / "data", XDG_STATE_HOME=home / "state",
                       G_DEBUG="fatal-criticals")
            subprocess.run([Path(DISPLAY).resolve(), program], env=env, cwd=home, check=True, timeout=12)
            app = home / "config" / "BloodStudio"
            self.assertEqual(list(app.iterdir()), [app / "roblox-client-id"])
            self.assertEqual((app / "roblox-client-id").read_bytes(), b"1234567890")


if __name__ == "__main__":
    unittest.main()
