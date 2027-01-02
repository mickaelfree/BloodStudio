# SPDX-License-Identifier: GPL-3.0-only
"""The desktop entry of Blood Photo. It goes away with the former window.
What the worker refuses and gives is in studio/temoins/photo_tests.blood."""
import os
from pathlib import Path
import shlex
import signal
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[1]
WORKER = ROOT / "build/bloodstudio-photo"
EDITOR = ROOT / "build/BloodStudio"
DISPLAY = ROOT / "build/test-display"


@unittest.skipUnless(WORKER.is_file(), "build the native Blood Photo worker")
class PhotoTests(unittest.TestCase):
    @unittest.skipUnless(sys.platform=="linux" and DISPLAY.is_file() and EDITOR.is_file(),
                         "requires the Linux editor and test display")
    def test_photo_launcher_opens_real_worker(self):
        # Launch the desktop entry directly on a private display. Only the
        # disposable session created by this test can receive the stop signal.
        path=ROOT/"BloodPhoto.desktop"
        command=next(line[5:] for line in path.read_text().splitlines() if line.startswith("Exec="))
        argv=shlex.split(command)
        self.assertEqual(argv[-1],"%k")
        self.assertIn("Terminal=false",path.read_text().splitlines())
        with tempfile.TemporaryDirectory() as home:
            env={"PATH":"/usr/bin:/bin","HOME":home,"LANG":"C.UTF-8","XDG_RUNTIME_DIR":home,
                 "G_DEBUG":"fatal-criticals","GSETTINGS_BACKEND":"memory"}
            child=subprocess.Popen([DISPLAY,*argv[:-1],path.as_uri()],env=env,cwd=home,
                                   start_new_session=True,stdout=subprocess.DEVNULL)
            seen=False
            try:
                limit=time.monotonic()+12
                while child.poll() is None and time.monotonic()<limit:
                    pending=[child.pid]
                    while pending:
                        pid=pending.pop()
                        folder=Path("/proc")/str(pid)
                        try:
                            if (folder/"exe").samefile(WORKER):
                                seen=True
                            for task in (folder/"task").iterdir():
                                pending.extend(map(int,(task/"children").read_bytes().split()))
                        except (FileNotFoundError,ProcessLookupError):
                            pass
                    if seen:
                        time.sleep(0.35)
                        self.assertIsNone(child.poll())
                        break
                    time.sleep(0.01)
                self.assertTrue(seen,"BloodPhoto.desktop did not launch the PNG worker")
            finally:
                if child.poll() is None:
                    os.killpg(child.pid,signal.SIGTERM)
                child.wait(timeout=5)


if __name__=="__main__":
    unittest.main()
