# SPDX-License-Identifier: GPL-3.0-only
"""Verify snapshot copying only. Editing or reserializing binary data is outside this test."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "studio" / "inspect"))
try:
    from check_hierarchy import expected
    from check_typed import OPAQUE, check_fixture, chunk, fixture
finally:
    sys.path.pop(0)


@unittest.skipUnless(sys.platform == "linux" and shutil.which("cc"), "requires a Linux C17 compiler")
class BinaryCopyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp = tempfile.TemporaryDirectory(prefix="binary copy build ")
        cls.addClassCleanup(tmp.cleanup)
        cls.writer = Path(tmp.name) / "copy"
        subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-pedantic", "-O2",
                        "-DBS_COPY_ONLY", ROOT / "studio/native/files.c",
                        Path(__file__).with_name("binary_copy_test.c"), "-Wl,--wrap=write,--wrap=fsync,--wrap=pread",
                        "-o", cls.writer], check=True, timeout=30)
        raw = fixture()
        end = chunk(b"END\0", b"</roblox>")
        assert raw.endswith(end)
        cls.data = raw[:-len(end)] + chunk(b"XTRA", bytes(range(256)) * 521) + end

    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="modèle privé ")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def save(self, path, mode, data=None):
        subprocess.run([self.writer, path, mode], input=self.data if data is None else data,
                       check=True, cwd=self.root, timeout=5)
        self.assertFalse(list(self.root.rglob(".bloodstudio-*")))

    def test_exact_snapshot(self):
        self.assertGreater(len(self.data), 2 * 65536)
        self.assertIn(OPAQUE, self.data)
        self.assertIn(b"XTRA", self.data)
        check_fixture(expected(self.data, None))
        for path in (Path("copie.rbxl"), self.root / "brume ⚓.rbxm"):
            self.save(path, "new")
            saved = self.root / path
            self.assertEqual(saved.read_bytes(), self.data)
            self.assertEqual(saved.stat().st_mode & 0o077, 0)
            self.assertEqual(saved.stat().st_nlink, 1)
            check_fixture(expected(saved.read_bytes(), None))

    def test_zero_and_block_boundaries(self):
        for size in (0, 1, 65535, 65536, 65537, 131072):
            with self.subTest(size=size):
                saved = self.root / str(size)
                self.save(saved, "new", self.data[:size])
                self.assertEqual(saved.read_bytes(), self.data[:size])

    def test_corruption_and_io_errors_leave_no_destination(self):
        for mode in ("middle", "last", "long", "short", "sync-error", "read-error", "early-eof"):
            with self.subTest(mode=mode):
                saved = self.root / (mode + ".rbxl")
                self.save(saved, mode)
                self.assertFalse(os.path.lexists(saved))

    def test_conflicts_leave_all_entries_untouched(self):
        target = self.root / "original.rbxl"
        target.write_bytes(self.data)
        hard = self.root / "hard.rbxl"
        os.link(target, hard)
        live = self.root / "live.rbxl"
        live.symlink_to(target)
        missing = self.root / "missing.rbxl"
        dangling = self.root / "dangling.rbxl"
        dangling.symlink_to(missing)
        for path in (target, hard, live, dangling):
            before = path.lstat()
            self.save(path, "existing", self.data[::-1])
            after = path.lstat()
            self.assertEqual((after.st_ino, after.st_mtime_ns), (before.st_ino, before.st_mtime_ns))
        self.assertEqual(target.read_bytes(), self.data)
        self.assertTrue(hard.samefile(target))
        self.assertEqual(live.readlink(), target)
        self.assertEqual(dangling.readlink(), missing)
        self.assertFalse(missing.exists())

    def test_failed_write_leaves_no_partial_file(self):
        self.save(self.root / "partial.rbxl", "full")
        self.assertEqual(list(self.root.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
