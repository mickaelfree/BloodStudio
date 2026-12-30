# SPDX-License-Identifier: GPL-3.0-only
"""Integration checks for the optional Linux Luau child process."""
from pathlib import Path
import subprocess
import unittest

HELPER = Path(__file__).resolve().parents[1] / "build" / "bloodstudio-luau"
UPDATE = "__bs_update(1,2.25,-3,4,5,6,7,8,9,10)"


@unittest.skipUnless(HELPER.is_file(), "build the optional Luau helper first")
class LuauTest(unittest.TestCase):
    def execute(self, source, success=True):
        if isinstance(source, str):
            source = source.encode()
        proc = subprocess.run([HELPER], input=source, capture_output=True, timeout=6)
        self.assertEqual(proc.returncode == 0, success, proc.stderr)
        self.assertLessEqual(len(proc.stderr), 4096)
        if not success:
            self.assertEqual(proc.stdout, b"")
            self.assertTrue(proc.stderr)
        return proc.stdout.decode("ascii"), proc.stderr.decode("utf8")

    def test_typed_luau_and_updates(self):
        rows, log = self.execute("""
            local update = __bs_update
            __bs_update = nil
            assert(__bs_update == nil and _G.__bs_update == nil)
            local n: number = 4
            n += 3
            if n < 10 then print("Départ & arrivée", n) end
            warn("Attention")
            update(1,2.25,-3,4,5,6,7,8,9,10)
        """)
        self.assertEqual(rows, "1 2.25 -3 4 5 6 7 8 9 10\n")
        self.assertEqual(log, "Départ & arrivée\t7\nwarn: Attention\n")

    def test_workspace_bindings(self):
        prelude = (HELPER.parents[1] / "studio/native/workspace.luau").read_text()
        rows, log = self.execute(prelude + """
            addPart(1, "Pont 01", 1,2,3, 5,6,7, 0,10,20)
            addPart = nil
            assert(__bs_update == nil)
            local p = game:GetService("Workspace"):FindFirstChild("Pont 01")
            p.Position += Vector3.new(2, 0, -4)
            p.Color = Color3.fromRGB(9,8,7)
            print(p.Name)
        """)
        self.assertEqual(log, "Pont 01\n")
        self.assertEqual(rows.splitlines(), [
            "1 3 2 -1 5 6 7 0 10 20", "1 3 2 -1 5 6 7 9 8 7",
        ])

    def test_libraries(self):
        self.execute("""
            assert(os == nil and io == nil and debug == nil and package == nil)
            assert(dofile == nil and load == nil and loadstring == nil and require == nil)
            assert(getfenv == nil and setfenv == nil and loadfile == nil)
            assert(math.sqrt(9) == 3 and utf8.len("café") == 4)
            assert(table.concat({"a", "b"}) == "ab")
        """)
        for code in ('os.getenv("HOME")', 'require("anything")', 'math.pi = 0'):
            with self.subTest(code=code):
                self.execute(code, False)

    def test_compile_and_runtime_errors(self):
        _, error = self.execute("local broken =", False)
        self.assertIn("compile", error)
        self.assertIn("Main:1", error)
        _, error = self.execute(UPDATE + '\nerror("interrompu")', False)
        self.assertIn("runtime", error)
        self.assertIn("Main:2", error)
        self.assertIn("interrompu", error)
        self.execute("error({})", False)

    def test_source_limits(self):
        self.execute(b"--" + b"x" * (2**21 - 2))
        for code in (b"--" + b"x" * (2**21 - 1), b"--\xff", b"\0", b"\x1bLua\x00"):
            self.execute(code, False)

    def test_no_log_injection_or_partial_utf8(self):
        rows, log = self.execute("""
            print(string.char(0, 27, 128, 194, 128, 226, 128, 174))
            print(string.rep("é", 9000))
        """)
        self.assertEqual(rows, "")
        self.assertNotIn("\x00", log)
        self.assertNotIn("\x1b", log)
        self.assertNotIn("\u202e", log)
        self.assertIn("truncated", log)
        _, error = self.execute('print(string.rep("A", 5000)) error("retained")', False)
        self.assertIn("retained", error)

    def test_invalid_or_excessive_updates(self):
        for bad in ("1", '"1",2,3,4,5,6,7,8,9,10', "0/0,2,3,4,5,6,7,8,9,10",
                    "math.huge,2,3,4,5,6,7,8,9,10"):
            with self.subTest(bad=bad):
                self.execute(f"__bs_update({bad})", False)
        rows, _ = self.execute(f"for i = 1, 2048 do {UPDATE} end")
        self.assertEqual(len(rows.splitlines()), 2048)
        self.execute(f"for i = 1, 2049 do {UPDATE} end", False)

    def test_memory(self):
        self.execute("local huge = buffer.create(100000000) print(huge)", False)

    def test_loop_deadline(self):
        _, error = self.execute("while true do end", False)
        self.assertIn("time limit", error)


if __name__ == "__main__":
    unittest.main()
