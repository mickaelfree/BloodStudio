# SPDX-License-Identifier: GPL-3.0-only
"""Blood game scripts -> Luau goldens, luau-analyze, and an offline Roblox stub."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
CLI = ROOT / "build" / "bloodstudio"
ANALYZE = ROOT / "studio" / "vendor" / "luau-analyze" / "luau-analyze"
def _luau():
    for candidate in (
        shutil.which("luau"),
        ROOT / "studio" / "vendor" / "luau-analyze" / "luau",
        ROOT / "build" / "luau",
        Path("/tmp/luau-dl/luau"),
    ):
        if candidate and Path(candidate).is_file():
            return str(candidate)
    return None

LUAU = _luau()

COIN = ROOT / "examples" / "CoinRush"
GOLDENS = [
    (COIN / "blood" / "Rules.blood", COIN / "src" / "ReplicatedStorage" / "Rules.luau"),
    (COIN / "blood" / "Main.server.blood", COIN / "src" / "ServerScriptService" / "Main.server.luau"),
]


@unittest.skipUnless(CLI.is_file(), "build the BloodStudio CLI first")
class ScriptTranspileTests(unittest.TestCase):
    def translate(self, path):
        proc = subprocess.run([CLI, "--transpile-script", path], capture_output=True, timeout=10)
        self.assertEqual(proc.returncode, 0, proc.stderr.decode("utf8", "replace"))
        return proc.stdout

    def test_coin_rush_goldens_match_the_translator(self):
        for source, golden in GOLDENS:
            with self.subTest(source=source.name):
                self.assertEqual(self.translate(source), golden.read_bytes())

    def test_rejects_invalid_script_without_partial_output(self):
        proc = subprocess.run(
            [CLI, "--transpile-script", "-"],
            input=b"namespace broken\npub fn f( { return 1 }\n",
            capture_output=True, timeout=10,
        )
        self.assertEqual(proc.returncode, 2)
        self.assertFalse(proc.stdout)
        self.assertIn(b"script:", proc.stderr)

    def test_gameplay_command_still_translates_the_original_subset(self):
        proc = subprocess.run(
            [CLI, "--transpile", ROOT / "examples" / "damage.blood"],
            capture_output=True, timeout=10,
        )
        self.assertEqual(proc.returncode, 0, proc.stderr.decode())
        self.assertTrue(proc.stdout.startswith(b"local function damage(power, armor)\n"))

    @unittest.skipUnless(ANALYZE.is_file(), "vendored luau-analyze is missing")
    def test_generated_luau_typechecks(self):
        rules = subprocess.run(
            [ANALYZE, "--mode=strict", GOLDENS[0][1]],
            capture_output=True, timeout=10,
        )
        self.assertEqual(rules.returncode, 0, rules.stdout.decode() + rules.stderr.decode())
        source = GOLDENS[1][1].read_text()
        prefixed = (
            "--!nonstrict\n"
            "game = {}\nworkspace = {}\nscript = {}\n"
            "Instance = {}\nVector3 = {}\nColor3 = {}\nCFrame = {}\n"
            "TweenInfo = {}\ntask = {}\n"
            + source.split("\n", 1)[1]
        )
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "main.luau"
            path.write_text(prefixed)
            main = subprocess.run([ANALYZE, path], capture_output=True, timeout=10)
        self.assertEqual(main.returncode, 0, main.stdout.decode() + main.stderr.decode())

    @unittest.skipUnless(LUAU, "a luau interpreter is required to run the stub")
    def test_coin_rush_runs_against_the_offline_stub(self):
        stub = (ROOT / "tests" / "roblox_stub.luau").read_text()
        rules = GOLDENS[0][1].read_text()
        main = GOLDENS[1][1].read_text().replace(
            'require(game:GetService("ReplicatedStorage"):WaitForChild("Rules"))',
            '__bs_require("Rules")',
        )
        driver = stub + "\nlocal Rules = (function()\n" + rules + "\nend)()\n__bs_register(\"Rules\", Rules)\n" + main + """
local coin = workspace:FindFirstChild("Coin0")
assert(coin, "coin spawned")
local character = Instance.new("Model")
character.Name = "Hero"
local humanoid = Instance.new("Humanoid")
humanoid.Parent = character
local hit = Instance.new("Part")
hit.Parent = character
coin.Touched:Fire(hit)
assert(coin.Parent == nil)
"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "coin.luau"
            path.write_text(driver)
            proc = subprocess.run([LUAU, path], capture_output=True, timeout=10)
            self.assertEqual(proc.returncode, 0, proc.stderr.decode() + proc.stdout.decode())
            self.assertIn(b"score 1", proc.stdout + proc.stderr)


if __name__ == "__main__":
    unittest.main()
