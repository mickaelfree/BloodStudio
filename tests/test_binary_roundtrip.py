# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the native save path with unchanged snapshots. No script runs."""
from concurrent.futures import ThreadPoolExecutor
import ctypes
from ctypes.util import find_library
from hashlib import sha256
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from threading import Barrier
import unittest

from test_binary_links import link_fixture

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "studio/inspect"))
try:
    from check_cli import FIXTURES
    from check_hierarchy import build, expected
    from check_typed import OPAQUE, check_fixture, chunk, fixture, frames, probe, rotation_fixture
finally:
    sys.path.pop(0)


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc"), "requires a Linux C17 compiler")
class BinaryRoundtripTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        temp = tempfile.TemporaryDirectory(prefix="snapshot writer ")
        cls.addClassCleanup(temp.cleanup)
        root = Path(temp.name)
        library = root / "writer.so"
        subprocess.run(["cc", "-std=c17", "-O2", "-fPIC", "-shared", "-DBS_COPY_ONLY",
                        ROOT / "studio/native/files.c", "-o", library], check=True, timeout=30)
        cls.writer = ctypes.CDLL(str(library)).bs_save_copy
        cls.writer.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, ctypes.c_size_t]
        cls.writer.restype = ctypes.c_bool
        cls.reader = build(root) if shutil.which("blood") else None

    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="snapshot copies ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def save(self, target, data):
        path = os.fsencode(target)
        return self.writer(path, len(path), data, len(data))

    def copy_and_decode(self, name, data, lz4=None):
        target = self.root / name
        before = expected(data, lz4)
        self.assertTrue(self.save(target, data))
        saved = target.read_bytes()
        self.assertEqual(sha256(saved).digest(), sha256(data).digest())
        self.assertEqual(saved, data)
        self.assertEqual(expected(saved, lz4), before)
        if self.reader:
            self.assertEqual(probe(self.reader, target), before)
        return before

    def test_synthetic_snapshots(self):
        # Exercise foreign property names, a multi-buffer unknown chunk and
        # bytes after END that the reader ignores but the copy must preserve.
        data = fixture(foreign=True)
        end = chunk(b"END\0", b"</roblox>")
        self.assertTrue(data.endswith(end))
        extended = data[:-len(end)] + chunk(b"XTRA", bytes(range(256)) * 521) + end + OPAQUE
        check_fixture(self.copy_and_decode("harbor.rbxl", extended))
        rows = self.copy_and_decode("links.rbxm", link_fixture())
        cable = next(row for row in rows if row["name"] == "Cable")
        self.assertEqual((cable["attachment0"], cable["attachment1"]), (0, 9))
        self.assertEqual(len(frames(self.copy_and_decode("rotations.rbxl", rotation_fixture()))), 24)

    @unittest.skipUnless(os.environ.get("FIXTURES"), "set FIXTURES to the pinned Rojo files")
    def test_pinned_rojo_snapshots(self):
        lib = find_library("lz4")
        self.assertTrue(lib, "Install liblz4 for the pinned Rojo fixtures")
        lz4 = ctypes.CDLL(lib).LZ4_decompress_safe
        lz4.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
        lz4.restype = ctypes.c_int
        total = 0
        # The allowlist and SHA-256 pins come from check_cli.py. Never
        # traverse a project directory or pass unchecked data to the decoder.
        for relative, digest in FIXTURES.items():
            with self.subTest(fixture=relative):
                source = Path(os.environ["FIXTURES"]) / relative
                data = source.read_bytes()
                self.assertEqual(sha256(data).hexdigest(), digest)
                rows = self.copy_and_decode(source.parent.name + source.suffix, data, lz4)
                total += len(rows)
                self.assertEqual(sha256(source.read_bytes()).hexdigest(), digest)
        self.assertEqual(total, 111)

    def test_concurrent_writers_commit_only_one_complete_copy(self):
        target = self.root / "shared.rbxl"
        inputs = [fixture(transparency=(i / 8, 0.625)) for i in range(8)]
        start = Barrier(len(inputs), timeout=10)

        def compete(data):
            start.wait()
            return self.save(target, data)

        # CDLL releases the Python GIL during the real C call.
        with ThreadPoolExecutor(max_workers=len(inputs)) as pool:
            successes = list(pool.map(compete, inputs))
        self.assertEqual(sum(successes), 1)
        winner = inputs[successes.index(True)]
        self.assertEqual(target.read_bytes(), winner)
        self.assertFalse(self.save(target, rotation_fixture()))
        self.assertEqual(target.read_bytes(), winner)
        self.assertEqual(list(self.root.iterdir()), [target])


if __name__ == "__main__":
    unittest.main()
