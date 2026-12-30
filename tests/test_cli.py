# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import json
import subprocess as sp
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / 'build' / 'bloodstudio'
SCRIPT = ROOT / 'studio/scene/examples/platform.scene'


class StudioTests(unittest.TestCase):
    def test_round_trip(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / 'test place.rbxlx'
            out.write_bytes(sp.check_output([BIN, '--export', SCRIPT]))
            report = json.loads(sp.check_output([BIN, '--stats', out]))
            self.assertEqual(report, {'instances': 4, 'max_depth': 2,
                                      'classes': {'Part': 3, 'Workspace': 1}})

    def test_rejects_bad_command_before_export(self):
        s = sp.run([BIN, '--export', '-'], capture_output=True,
                   input=b'add A 1 1 1 1 1 1\ndelete\nmove 1 2 3\n')
        self.assertEqual(s.returncode, 2)
        self.assertEqual(s.stdout, b'')
        self.assertIn(b'line 3', s.stderr)

    def test_bad_path_and_unknown_option(self):
        for args, code in ((['--export', '/no-such-input-42.scene'], 1), (['--bad'], 2)):
            s = sp.run([BIN, *args], capture_output=True)
            self.assertEqual(s.returncode, code)
            self.assertTrue(s.stderr)
            self.assertFalse(s.stdout)

    def test_help(self):
        self.assertIn(b'BloodStudio', sp.check_output([BIN, '--help']))

    def test_preview_has_three_faces_per_block(self):
        svg = ET.fromstring(sp.check_output([BIN, '--preview', SCRIPT]))
        self.assertEqual(len(svg.findall('.//{*}polygon')), 9)
        self.assertFalse(svg.findall('.//{*}script'))

    def test_edit_reopens_and_preserves_every_other_byte(self):
        before = sp.check_output([BIN, '--export', SCRIPT])
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'imported.rbxlx'
            path.write_bytes(before)
            def edit(command):
                return sp.run([BIN, '--edit', path, '-'], input=command, capture_output=True)
            self.assertEqual(edit(b'').stdout, before)
            after = edit(b'select 2\nmove 0 2 0\n')
            self.assertEqual(after.returncode, 0)
            self.assertEqual(after.stdout, before.replace(b'<Y>1.0</Y><Z>0.0</Z><R00>',
                                                          b'<Y>3.0</Y><Z>0.0</Z><R00>'))
            self.assertNotEqual(before, after.stdout)
            self.assertEqual(edit(b'undo\n').returncode, 2)
            self.assertEqual(path.read_bytes(), before)
            path.write_bytes(before.replace(b'<bool name="Anchored">true', b'<bool name="Anchored">false'))
            refused = edit(b'')
            self.assertEqual(refused.returncode, 1)
            self.assertFalse(refused.stdout)

    def test_binary_classes(self):
        import struct
        header = struct.pack('<14sHIIQ', b'<roblox!\x89\xff\r\n\x1a\n', 0, 1, 2, 0)
        inst = struct.pack('<II4sBI', 0, 4, b'Part', 0, 2) + bytes(8)
        chunk = struct.pack('<4sIII', b'INST', 0, len(inst), 0) + inst
        end = struct.pack('<4sIII9s', b'END\0', 0, 9, 0, b'</roblox>')
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp) / 'parts.rbxm'
            file.write_bytes(header + chunk + end)
            result = json.loads(sp.check_output([BIN, '--classes', file]))
            self.assertEqual(result['instances'], 2)
            self.assertEqual(result['types'][0]['name'], 'Part')
            file.write_bytes(header + end)
            bad = sp.run([BIN, '--classes', file], capture_output=True)
            self.assertEqual(bad.returncode, 1)
            self.assertFalse(bad.stdout)
