# SPDX-License-Identifier: GPL-3.0-only
"""Run the Studio probe against the local live simulator with synthetic players.

This exercises the Luau runtime embedded in the Blood sources. It neither runs
the Blood compiler nor connects to Roblox Studio.
"""
from pathlib import Path
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]
HELPER = ROOT / "build" / "bloodstudio-luau"
SIM = ROOT / "studio" / "sim"


def constant(module, name):
    text = (SIM / (module + ".blood")).read_text(encoding="utf-8")
    return text.split(f'priv const {name}: str = r##"', 1)[1].split('"##', 1)[0]


def runtime():
    # Keep the same module order and substitutions as sim.existing.
    names = ("names types engine world classes services solids physics bodies "
             "gui play places effects live")
    parts = []
    for name in names.split():
        text = constant("existing_" + name, "EXISTING_" + name.upper())
        if name == "play":
            for key in ("limbs", "always"):
                text = text.replace("--@" + key + "\n", constant("sim", key.upper()))
        parts.append(text)
    return "".join(parts)


SETUP = """
local spawnPoint = Instance.new("SpawnLocation")
spawnPoint.Enabled, spawnPoint.Neutral, spawnPoint.Anchored = true, true, true
spawnPoint.Parent = workspace
local seat = Instance.new("Seat")
seat.Anchored, seat.Position, seat.Parent = true, Vector3.new(12, 2, 0), workspace
local players = game:GetService("Players")
local look = Instance.new("HumanoidDescription")
look.HatAccessory = "101"
local guide = players:CreateHumanoidModelFromDescriptionAsync(look, Enum.HumanoidRigType.R15)
guide.Name = "Personnage"
guide.HumanoidRootPart.Anchored = true
guide:PivotTo(CFrame.new(-15, 3, 7))
guide.Parent = workspace
players.PlayerAdded:Connect(function(player)
    player.Chatted:Connect(function(message)
        if message == "sit" then seat:Sit(player.Character.Humanoid)
        elseif message == "stand" then player.Character.Humanoid.Sit = false end
    end)
end)
"""
BEGIN = 'r15\njoin\tMia\t0\t10\t0\njoin\tLeo\t5\t10\t0\nstep\t0.05\nstep\t0.3\n'
TRANSFER = ('say\tMia\tsit\nstep\t0.2\nsay\tMia\tstand\nstep\t0.2\n'
            'say\tLeo\tsit\nstep\t0.2\nstep\t0.2\n')


@unittest.skipUnless(HELPER.is_file(), "build the optional Luau helper first")
class LiveGuideTest(unittest.TestCase):
    def play(self, expected=None, actions=TRANSFER):
        probe = (ROOT / "tests/studio/validate_r15.server.luau").read_text(encoding="utf-8")
        if expected is not None:
            marker = "local expectedAccessory = nil"
            self.assertEqual(probe.count(marker), 1)
            probe = probe.replace(marker, f"local expectedAccessory = {expected}")
        source = (runtime() + '\n__code(1,"ServerScriptService/Rig",1,function(script,_G,shared) return function()\n'
                  + SETUP + probe + r"""
end end)
__tree("","ServerScriptService\nScript\n","1\t0\t1\t\tServerScriptService\n2\t1\t2\t1\tRig\n")
__furnish()
return __live({})
""").encode()
        request = f"program {len(source)}\n".encode() + source + (BEGIN + actions).encode()
        result = subprocess.run([HELPER, "--live", "--game"], input=request,
                                capture_output=True, timeout=12)
        self.assertEqual(result.returncode, 0, result.stderr)
        output = result.stdout.decode()
        self.assertNotIn("fail\t", output)
        return "\n".join(line for line in output.splitlines() if line.startswith("log\t"))

    def test_two_players_and_optional_accessory(self):
        for expected in (None, 101):
            with self.subTest(expected=expected):
                logs = self.play(expected)
                self.assertNotIn("log\terror", logs)
                self.assertIn("server check passed", logs)
                self.assertIn("seat handoff passed", logs)
                self.assertEqual("applied accessory ID matched" in logs, expected is not None)

    def test_same_player_cannot_complete_handoff(self):
        logs = self.play(actions=TRANSFER.replace("Leo", "Mia") + "step\t0.5\n" * 182)
        self.assertNotIn("log\terror", logs)
        self.assertIn("seat occupied", logs)
        self.assertIn("seat handoff not observed", logs)
        self.assertNotIn("seat handoff passed", logs)

    def test_missing_accessory_fails_after_deadline(self):
        logs = self.play(102, "step\t0.5\n" * 94)
        self.assertIn("accessory missing from applied NPC description", logs)
        self.assertNotIn("server check passed", logs)


if __name__ == "__main__":
    unittest.main()
