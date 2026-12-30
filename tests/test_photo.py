# SPDX-License-Identifier: GPL-3.0-only
"""Blood Photo worker and desktop entry. All fixtures are local and generated."""
import os
from pathlib import Path
import shlex
import signal
import struct
import subprocess
import sys
import tempfile
import time
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
WORKER = ROOT / "build/bloodstudio-photo"
EDITOR = ROOT / "build/BloodStudio"
DISPLAY = ROOT / "build/test-display"


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag+data))


def tiny(extra=b"", width=1, height=1, pixel=b"\x91\x90\x82\xff"):
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + extra
            + chunk(b"IDAT", zlib.compress(b"\0"+pixel)) + chunk(b"IEND", b""))


@unittest.skipUnless(WORKER.is_file(), "build the native Blood Photo worker")
class PhotoTests(unittest.TestCase):
    def invoke(self, data, *args, success=True):
        proc = subprocess.run([WORKER, *(args or ("icon","100","50","50","0","0","0","0","0","0",""))],
                              input=data, capture_output=True, timeout=10)
        self.assertEqual(proc.returncode == 0, success, proc.stderr)
        if not success:
            self.assertFalse(proc.stdout)
        return proc.stdout

    def test_bad_png_has_no_partial_result(self):
        bad = bytearray(tiny())
        bad[-1] ^= 1
        for data in (b"", bad, tiny()[:-4], tiny()+b"x", tiny(width=16385),
                     tiny(width=16384,height=1025), tiny(chunk(b"acTL",b"12345678")),
                     tiny(chunk(b"UNKN",b"future")), tiny(pixel=b"X"),
                     tiny(pixel=b"ABCDE"), tiny(chunk(b"PLTE",b"abc")*2),
                     tiny(chunk(b"tRNS",b"ab")), tiny(chunk(b"PLTE",b"xy"))):
            with self.subTest(length=len(data)):
                self.invoke(data, success=False)

    def test_no_metadata_or_hidden_colors(self):
        out = self.invoke(tiny(chunk(b"tEXt",b"Comment\0private sample")))
        self.assertEqual(out, self.invoke(tiny()))
        self.assertEqual(struct.unpack_from(">II",out,16),(512,512))
        self.assertNotIn(b"private sample",out)
        self.assertEqual(self.invoke(tiny(pixel=b"\xff\0\0\0")),
                         self.invoke(tiny(pixel=b"\0\xff\0\0")))

    def test_indexed_png_and_joined_caption(self):
        image = (b"\x89PNG\r\n\x1a\n"
                 + chunk(b"IHDR",struct.pack(">IIBBBBB",1,1,8,3,0,0,0))
                 + chunk(b"PLTE",b"\x91\x90\x82") + chunk(b"tRNS",b"\xff")
                 + chunk(b"IDAT",zlib.compress(b"\0\0")) + chunk(b"IEND",b""))
        self.assertEqual(self.invoke(image), self.invoke(tiny()))
        self.invoke(image,"icon","100","50","50","0","0","0","0","0","0","Play 👩‍🚀")

    def test_invalid_recipe_has_no_output(self):
        for slot, value in [(0,"gallery"),(1,"99"),(4,"-101"),(8,"101"),(10,"x\ny"),(10,"é"*41)]:
            args=["thumbnail","100","50","50","0","0","0","0","0","0",""]
            args[slot]=value
            self.invoke(tiny(),*args,success=False)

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
