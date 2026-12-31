# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import json
import subprocess as sp
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / 'build' / 'bloodstudio'
HUD = ROOT / 'studio/ui/examples/hud.ui'


class UiTests(unittest.TestCase):
    def test_check_and_devices(self):
        report = sp.check_output([BIN, '--ui-check', HUD], text=True)
        self.assertIn('ok 22 instances', report)
        devices = sp.check_output([BIN, '--ui-devices'], text=True)
        self.assertIn('phone 390x844', devices)
        self.assertIn('console', devices)

    def test_preview_svg_and_png_at_phone_size(self):
        svg = ET.fromstring(sp.check_output([BIN, '--ui-preview', HUD, 'phone']))
        self.assertEqual(svg.attrib['width'], '390')
        self.assertEqual(svg.attrib['height'], '844')
        self.assertTrue(svg.findall('.//{*}text'))
        png = sp.check_output([BIN, '--ui-png', HUD, 'phone'])
        self.assertTrue(png.startswith(b'\x89PNG\r\n\x1a\n'))
        self.assertEqual(png[16:24], b'\x00\x00\x01\x86\x00\x00\x03\x4c')

    def test_exports_xml_and_binary_models(self):
        xml = sp.check_output([BIN, '--ui-export', HUD])
        tree = ET.fromstring(xml)
        classes = [item.attrib['class'] for item in tree.findall('.//Item')]
        self.assertIn('StarterGui', classes)
        self.assertIn('ScreenGui', classes)
        self.assertIn('UIListLayout', classes)
        rbxm = sp.check_output([BIN, '--ui-rbxm', HUD])
        self.assertTrue(rbxm.startswith(b'<roblox!'))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'hud.rbxm'
            path.write_bytes(rbxm)
            report = json.loads(sp.check_output([BIN, '--classes', path]))
            self.assertEqual(report['instances'], 22)
            self.assertGreaterEqual(report['classes'], 8)

    def test_rojo_project_and_invalid_document(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp) / 'hud-rojo'
            sp.check_output([BIN, '--ui-rojo', HUD, dest])
            project = json.loads((dest / 'default.project.json').read_text())
            self.assertEqual(project['tree']['StarterGui']['$path'], 'src/StarterGui')
            self.assertTrue((dest / 'src/StarterGui/JumpHud.rbxmx').is_file())
        bad = sp.run([BIN, '--ui-check', '-'], input=b'ui Broken { Frame A { } }\n', capture_output=True)
        self.assertEqual(bad.returncode, 2)
        self.assertFalse(bad.stdout)

    def test_help_lists_ui_commands(self):
        self.assertIn(b'--ui-preview', sp.check_output([BIN, '--help']))
