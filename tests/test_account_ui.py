# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the native account menu with a disposable home and no real login."""
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

PACKAGES = ["gtk4 >= 4.10", "libcurl >= 7.85", "jansson >= 2.10"]
SOURCE = Path(__file__).resolve().with_name("account_ui_mock.c")
NATIVE = SOURCE.parents[1] / "studio" / "native"
DISPLAY = os.environ.get("BLOODSTUDIO_TEST_DISPLAY")
CLIENT = b"1234567890123456789"


@unittest.skipUnless(DISPLAY and sys.platform == "linux" and shutil.which("cc") and shutil.which("pkg-config"),
                     "requires the Linux editor build tools and BLOODSTUDIO_TEST_DISPLAY")
class AccountMenuTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if subprocess.run(["pkg-config", "--exists", *PACKAGES]).returncode:
            raise unittest.SkipTest("optional desktop account dependencies unavailable")
        flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", *PACKAGES], text=True)
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.test = Path(work.name) / "account_ui_mock"
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=c17", SOURCE,
                        NATIVE / "account_request.c", NATIVE / "account_transport.c",
                        "-Wl,--wrap=gtk_uri_launcher_launch", "-Wl,--wrap=gtk_uri_launcher_launch_finish",
                        "-Wl,--wrap=bs_fetch_profile", "-Wl,--wrap=curl_easy_perform",
                        *shlex.split(flags), "-o", cls.test], check=True)

    def exercise(self, scenario):
        with tempfile.TemporaryDirectory() as work:
            home = Path(work)
            config = home / "config"
            config.mkdir(mode=0o700)
            app = config / "BloodStudio"
            saved = app / "roblox-client-id"
            if scenario != "setup":
                app.mkdir(mode=0o700)
                saved.write_bytes(CLIENT)
                saved.chmod(0o600)
            env = dict(os.environ, HOME=work, BS_ACCOUNT_TEST_HOME=work,
                       XDG_CONFIG_HOME=str(config), XDG_RUNTIME_DIR=work,
                       XDG_CACHE_HOME=str(home / "cache"), XDG_DATA_HOME=str(home / "data"),
                       XDG_STATE_HOME=str(home / "state"), G_DEBUG="fatal-criticals")
            subprocess.run([Path(DISPLAY).resolve(), self.test, scenario], env=env, cwd=work,
                           check=True, timeout=15)
            self.assertEqual(list(app.iterdir()), [saved])
            self.assertFalse(saved.is_symlink())
            self.assertEqual(saved.stat().st_mode & 0o777, 0o600)
            self.assertEqual(saved.read_bytes(), CLIENT)
            for path in home.rglob("*"):
                if path.is_file() and not path.is_symlink():
                    body = path.read_bytes()
                    for value in (b"mock-auth-code", b"MockPilot", b"Mock Captain", b"code_challenge="):
                        self.assertNotIn(value, body, str(path))

    def test_setup_save_decline_restart(self):
        self.exercise("setup")

    def test_blocked_port_browser_and_exchange_errors(self):
        self.exercise("errors")

    def test_cancel_retry_and_close_mid_exchange(self):
        self.exercise("late")

    def test_profile_sign_out_expiry_and_restart(self):
        self.exercise("profile")


if __name__ == "__main__":
    unittest.main()
