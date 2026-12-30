# SPDX-License-Identifier: GPL-3.0-only
"""Blood gameplay source -> native CLI -> isolated Luau VM, entirely offline."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
CLI = ROOT / "build" / "bloodstudio"
LUAU = ROOT / "build" / "bloodstudio-luau"
EXAMPLE = ROOT / "examples" / "damage.blood"
BLOOD = shutil.which("blood")

SCORE = b"""namespace gameplay

pub fn score(a: i32, b: i32) -> i32 {
    let p: i32 = a - b * 2 - 3
    if p != -1 { return -(a+b) } else { return -2147483648 }
}
"""

# Compile the original functions in a fresh package, without the translator.
# Capture every signed result exactly, including values which exceed the
# nine significant digits emitted by the editor's Part property protocol.
DRIVER = r"""namespace gameplay

pub fn main() -> u8 needs { std.sys.Stdio } {
    let results = ""
    for i in 0u64..123 {
        for j in 0u64..123 {
            let a = i.to_i32() - 2
            let b = j.to_i32() - 2
            results.push("${damage(a,b)} ${score(a,b)}\n")
        }
    }
    std.sys.Stdio.write_out(results) catch { std.sys.IoError { .. } => return 1 }
    0
}
"""


@unittest.skipUnless(CLI.is_file(), "build the BloodStudio CLI first")
class TranspileTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="blood gameplay ")
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name)

    def invoke(self, command, source=b"", status=0, timeout=10):
        proc = subprocess.run(command, cwd=self.work, input=source, capture_output=True,
                              timeout=timeout)
        self.assertEqual(proc.returncode, status, proc.stderr.decode("utf8", "replace"))
        if status:
            self.assertFalse(proc.stdout)
            self.assertTrue(proc.stderr)
        return proc

    def translate(self, source):
        return self.invoke([CLI, "--transpile", "-"], source).stdout

    def test_file_stdin_and_limits(self):
        source = EXAMPLE.read_bytes()
        code = self.translate(source)
        self.assertTrue(code.startswith(b"local function damage(power, armor)\n"))
        self.assertEqual(self.invoke([CLI, "--transpile", EXAMPLE]).stdout, code)
        self.assertEqual(self.translate(source.ljust(8192)), code)
        self.assertEqual(EXAMPLE.read_bytes(), source)
        for data in (source.ljust(8193), b"\xff"):
            for stdin in (True, False):
                with self.subTest(length=len(data), stdin=stdin):
                    path = self.work / "input.blood"
                    path.write_bytes(data)
                    self.invoke([CLI, "--transpile", "-" if stdin else path],
                                data if stdin else b"", status=1)
                    self.assertEqual(path.read_bytes(), data)

    def test_rejects_capture_and_untranslated_suffix_without_partial_output(self):
        for text in ("pub fn type(n: i32) -> i32 { return n }",
                     "pub fn f(error: i32) -> i32 { return error }",
                     "pub fn f(x: i32) -> i32 { let __bs_i32 = x\nreturn x }",
                     "pub fn f(x: i32) -> i32 { return game.GetService(x) }",
                     "pub fn f(x: i32) -> i32 { return x } require(123)",
                     "pub fn f(x: i32) -> i32 { if x == 0 { return 3 } }",
                     "pub fn f(x: i32) -> i32 { if x == 0 { let t = 3\nreturn t } else { return t } }"):
            with self.subTest(text=text):
                proc = self.invoke([CLI, "--transpile", "-"],
                                   ("namespace gameplay\n" + text).encode(), status=2)
                self.assertIn(b"gameplay:", proc.stderr)
        self.assertEqual(list(self.work.iterdir()), [])

    @unittest.skipUnless(LUAU.is_file(), "build the optional Luau helper first")
    def test_luau_guard_and_live_local_calls(self):
        code = self.translate(EXAMPLE.read_bytes()) + self.translate(SCORE)
        self.invoke([LUAU], code + b"""
            assert(damage(120, 45) == 75 and damage(30, 45) == 0)
            assert(score(4, 1) == -2147483648 and score(5, 1) == -6)
            assert(damage(2147483647, 0) == 2147483647)
            assert(damage(-2147483648, 0) == 0)
        """)
        for bad in (b"damage(2147483648,1)", b"damage(-2147483648,1)", b"damage(1,0.5)",
                    b"damage(1,0/0)", b"damage(math.huge,1)", b'damage(1,"2")',
                    b"score(2147483647,1073741824)"):
            with self.subTest(call=bad):
                result = self.invoke([LUAU], code + bad, status=3)
                self.assertIn(b"Blood i32 out of range", result.stderr)

    @unittest.skipUnless(BLOOD and LUAU.is_file(), "requires Blood and the Luau helper")
    def test_native_optimized_result_parity(self):
        (self.work / "package.blood").write_text(
            'Package { name: "gameplay", entry: "gameplay.main", caps: [.Stdio] }\n')
        source = EXAMPLE.read_bytes()
        (self.work / "damage.blood").write_bytes(source)
        (self.work / "score.blood").write_bytes(SCORE)
        (self.work / "driver.blood").write_text(DRIVER)
        native = self.work / "reference"
        self.invoke([BLOOD, "build", "--release", "--opt", "3", "-o", native], timeout=120)
        rows = [tuple(map(int, row.split())) for row in self.invoke([native]).stdout.splitlines()]
        self.assertEqual(len(rows), 123 * 123)
        expected = ",".join(f"{d},{s}" for d, s in rows)
        script = self.translate(source) + self.translate(SCORE) + ("""
            local expected = {%s}
            local i = 1
            for a = -2, 120 do
                for b = -2, 120 do
                    assert(damage(a, b) == expected[i], "damage " .. i)
                    assert(score(a, b) == expected[i + 1], "score " .. i)
                    i += 2
                end
            end
            assert(i == #expected + 1)
        """ % expected).encode()
        self.invoke([LUAU], script)
