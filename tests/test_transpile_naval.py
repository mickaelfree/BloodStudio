# SPDX-License-Identifier: GPL-3.0-only
"""Compare the native naval rules with one translated chunk in the editor's Luau VM."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
CLI = ROOT / "build" / "bloodstudio"
LUAU = ROOT / "build" / "bloodstudio-luau"
EXAMPLE = ROOT / "examples" / "naval.blood"
BLOOD = shutil.which("blood")

# Emit each distinct argument tuple once, in the order used by the Luau driver.
DRIVER = r"""namespace gameplay

pub fn main() -> u8 needs { std.sys.Stdio } {
    let results = ""
    for p in 0u64..26 {
        let power = p.to_i32() * 10
        for a in 0u64..16 {
            let armor = a.to_i32() * 15
            results.push("${cannon_hit(power, armor)}\n")
            for n in 0u64..6 {
                let hits = n.to_i32()
                results.push("${broadside(power, armor, hits)}\n")
                for h in 0u64..10 {
                    let hull = h.to_i32() * 50
                    results.push("${hull_after_volley(hull, power, armor, hits)}\n")
                }
            }
        }
    }
    std.sys.Stdio.write_out(results) catch { std.sys.IoError { .. } => return 1 }
    0
}
"""

LUAU_CHECK = b"""
local i = 1
local function check(actual)
    assert(actual == expected[i], "naval result " .. i)
    i += 1
end
for power = 0, 250, 10 do
    for armor = 0, 225, 15 do
        check(cannon_hit(power, armor))
        for hits = 0, 5 do
            check(broadside(power, armor, hits))
            for hull = 0, 450, 50 do
                check(hull_after_volley(hull, power, armor, hits))
            end
        end
    end
end
assert(i == #expected + 1)
"""


def reference():
    for power in range(0, 251, 10):
        for armor in range(0, 226, 15):
            hit = max(0, power - armor)
            yield hit
            for hits in range(6):
                total = hit * hits
                yield total
                for hull in range(0, 451, 50):
                    yield max(0, hull - total)


@unittest.skipUnless(BLOOD, "requires the Blood compiler")
class NavalParityTests(unittest.TestCase):
    def invoke(self, command, source=b"", timeout=10):
        result = subprocess.run(command, cwd=self.work, input=source, capture_output=True,
                                timeout=timeout)
        self.assertEqual(result.returncode, 0, result.stderr.decode("utf8", "replace"))
        return result.stdout

    def test_native_optimized_result_parity(self):
        with tempfile.TemporaryDirectory(prefix="blood naval ") as tmp:
            self.work = Path(tmp)
            (self.work / "package.blood").write_text(
                'Package { name: "gameplay", entry: "gameplay.main", caps: [.Stdio] }\n')
            source = EXAMPLE.read_bytes()
            path = self.work / "naval.blood"
            path.write_bytes(source)
            (self.work / "driver.blood").write_text(DRIVER)
            native = self.work / "reference"
            self.invoke([BLOOD, "build", "--release", "--opt", "3", "-o", native], timeout=120)
            rows = list(map(int, self.invoke([native]).splitlines()))
            self.assertEqual(len(rows), 26 * 16 * (1 + 6 * (1 + 10)))
            for index, (actual, wanted) in enumerate(zip(rows, reference(), strict=True)):
                self.assertEqual(actual, wanted, f"native result {index + 1}")
            if not (CLI.is_file() and LUAU.is_file()):
                self.skipTest("build the BloodStudio CLI and Luau helper for parity")
            code = self.invoke([CLI, "--transpile", path])
            self.assertEqual(path.read_bytes(), source)
            expected = ",".join(map(str, rows)).encode("ascii")
            self.invoke([LUAU], code + b"\nlocal expected = {" + expected + b"}\n" + LUAU_CHECK)


if __name__ == "__main__":
    unittest.main()
