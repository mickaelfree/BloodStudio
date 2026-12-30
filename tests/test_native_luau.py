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

    def test_r15_guide_yields_to_the_offline_runtime(self):
        native = HELPER.parents[1] / "studio/native"
        setup = (native / "workspace.luau").read_text() + "addPart = nil\n"
        rows, log = self.execute(setup + (native / "character.luau").read_text())
        self.assertEqual(rows, "")
        self.assertIn("R15 preview requires Roblox Studio", log)

    def test_two_client_probe_is_inert_outside_studio_servers(self):
        probe = (HELPER.parents[1] / "tests/studio/validate_r15.server.luau").read_text()
        self.assertEqual(self.execute(probe), ("", ""))
        for studio, server in (("false", "true"), ("true", "false")):
            prefix = """
                local Instance = {}
                local service = {
                    IsStudio = function() return %s end,
                    IsServer = function() return %s end
                }
                local game = {GetService = function(_, name)
                    assert(name == "RunService")
                    return service
                end}
            """ % (studio, server)
            self.assertEqual(self.execute(prefix + probe), ("", ""))

    def probe_fixture(self):
        probe = (HELPER.parents[1] / "tests/studio/validate_r15.server.luau").read_text()
        setup = """
            local Instance, workspace, game = {}, {}, {}
            local Enum = {HumanoidRigType = {R15 = 15}}
            local players = {}
            local function object(kind)
                local obj = {}
                function obj:IsA(name) return kind == name end
                return obj
            end
            local seat, pad = object("Seat"), object("SpawnLocation")
            seat.Parent = workspace
            pad.Enabled, pad.Neutral = true, true
            local function model()
                local m = object("Model")
                m.h = {Health = 100, Parent = m, RigType = 15}
                function m:IsDescendantOf(root) return root == workspace end
                function m:FindFirstChildOfClass(name) if name == "Humanoid" then return self.h end end
                function m:FindFirstChild(name)
                    if name == "HumanoidRootPart" then return object("BasePart") end
                end
                return m
            end
            local a, b, npc = model(), model(), model()
            local p, q = {Character = a, Parent = players}, {Character = b, Parent = players}
            function workspace:GetChildren() return {a, b, npc, pad, seat} end
            function players:GetPlayers() return {p, q} end
            function players:GetPlayerFromCharacter(m)
                if m == a then return p elseif m == b then return q end
            end
            function game:GetService(name)
                if name == "Players" then return players end
                assert(name == "RunService")
                return {IsStudio = function() return true end, IsServer = function() return true end}
            end
            local now = 0
            local function time() return now end
            local task = {}
            function task.wait()
                now += 1
                seat.Occupant = nil
                if now == 1 then seat.Occupant = a.h end
                if now == 3 then seat.Occupant = b.h end
                if seat.Occupant then seat.Occupant.SeatPart = seat end
            end
        """
        return setup, probe

    def test_two_client_probe_server_contract_with_fake_services(self):
        setup, probe = self.probe_fixture()
        rows, log = self.execute(setup + probe)
        self.assertEqual(rows, "")
        self.assertIn("seat handoff passed", log)
        for change, expected in [
            ("q.Character = a", "distinct live characters"),
            ("npc.h.RigType = 6", "number of live R15 NPCs"),
            ("seat.Disabled = true", "missing enabled seat"),
            ("pad.Neutral = false", "missing neutral enabled spawn"),
        ]:
            with self.subTest(change=change):
                _, log = self.execute(setup + change + "\n" + probe, False)
                self.assertIn(expected, log)
        _, log = self.execute(setup.replace("now == 3", "now == 1") + probe)
        self.assertNotIn("seat handoff passed", log)
        self.assertIn("handoff not observed", log)

    def test_seat_handoff_requires_original_clients_and_live_occupants(self):
        setup, probe = self.probe_fixture()
        # GetPlayers() order may change between calls on the server.
        reverse = 'function players:GetPlayers() return {q, p} end'
        _, log = self.execute(setup.replace("now += 1", "now += 1\n" + reverse) + probe)
        self.assertIn("seat handoff passed", log)
        for action in [
            "q.Parent = nil; q = {Character = b, Parent = players}",
            "function players:GetPlayers() return {p, q, {}} end",
            "b.h.Health = 0",
            "seat.Disabled = true",
            "seat.Parent = nil",
        ]:
            with self.subTest(action=action):
                late_change = "if now == 3 then " + action + " end"
                _, log = self.execute(setup.replace("now += 1", "now += 1\n" + late_change) + probe)
                self.assertNotIn("seat handoff passed", log)

    def test_applied_accessory_requires_matching_id_on_the_r15_npc(self):
        setup, probe = self.probe_fixture()
        probe = probe.replace("local expectedAccessory = nil", "local expectedAccessory = 777")
        setup += """
            local outstanding = 0
            function npc.h:GetAppliedDescription()
                assert(outstanding == 0)
                outstanding += 1
                local description = {}
                function description:GetAccessories(includeRigid)
                    assert(includeRigid)
                    return {{AssetId = 999}, {AssetId = 777}}
                end
                function description:Destroy() outstanding -= 1 end
                return description
            end
        """
        # Always release a temporary description, even if Roblox fails to
        # read its accessories. A later successful sample may recover.
        for fail_at in ("description", "accessories"):
            with self.subTest(fail_at=fail_at):
                trigger = ("function npc.h:GetAppliedDescription()" if fail_at == "description"
                           else "function description:GetAccessories(includeRigid)")
                failing = setup.replace(trigger, trigger + '\n if now == 0 then error("transient") end')
                _, log = self.execute(failing + probe + "\nassert(outstanding == 0)")
                self.assertIn("applied accessory ID matched", log)
                persistent = failing.replace("now == 0", "now >= 0")
                _, log = self.execute(persistent + probe, False)
                self.assertIn("accessory description unavailable", log)
                self.assertNotIn("server check passed", log)
        _, log = self.execute(setup + probe)
        self.assertIn("applied accessory ID matched", log)
        self.assertIn("seat handoff passed", log)
        _, log = self.execute(setup.replace("AssetId = 777", "AssetId = 778") + probe, False)
        self.assertIn("accessory missing", log)
        self.assertNotIn("server check passed", log)

    def test_spawn_and_seat_bindings(self):
        prelude = (HELPER.parents[1] / "studio/native/workspace.luau").read_text()
        setup = prelude + """
            addPart(1, "SpawnLocation", 0,0,0, 8,1,8, 0,0,0, "Part")
            addPart(2, "Pier", 5,0,5, 6,1,6, 9,8,7, "SpawnLocation")
            addPart(3, "Bench", 6,2,6, 2,1,2, 1,2,3, "Seat")
            addPart = nil
            local block, pad, seat = workspace.SpawnLocation, workspace.Pier, workspace.Bench
        """
        rows, log = self.execute(setup + """
            assert(block.ClassName == "Part" and not block:IsA("SpawnLocation"))
            assert(block.Enabled == nil and block.Disabled == nil)
            assert(pad.ClassName == "SpawnLocation" and pad:IsA("SpawnLocation"))
            assert(pad.Enabled and pad.Neutral and not pad:IsA("Seat"))
            assert(seat.ClassName == "Seat" and seat:IsA("Seat"))
            assert(seat.Disabled == false and not seat:IsA("SpawnLocation"))
            for _, item in workspace:GetChildren() do
                assert(item:IsA("Part") and item:IsA("BasePart") and item:IsA("Instance"))
                assert(item:IsA("FormFactorPart") and item:IsA("PVInstance") and item:IsA("Object"))
                assert(not item:IsA("Player") and not item:IsA("Humanoid"))
            end
            pad.Position += Vector3.new(2,0,0)
            seat.Color = Color3.fromRGB(4,5,6)
        """)
        self.assertEqual(log, "")
        self.assertEqual(rows.splitlines(), [
            "2 7 0 5 6 1 6 9 8 7", "3 6 2 6 2 1 2 4 5 6",
        ])
        for code in ('pad.Enabled = false', 'pad.Neutral = false', 'seat.Disabled = true',
                     'pad.ClassName = "Part"', 'seat.Occupant = block', 'game:GetService("Players")'):
            with self.subTest(code=code):
                self.execute(setup + "seat.Size = Vector3.one\n" + code, False)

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
