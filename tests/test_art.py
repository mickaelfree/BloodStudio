# SPDX-License-Identifier: GPL-3.0-only
import json
import os
import subprocess as sp
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'build' / 'bloodstudio-art'


@unittest.skipUnless(ART.is_file(), 'build bloodstudio-art with make art')
class ArtCliTests(unittest.TestCase):
    def run_art(self, *args, cwd=None, env=None):
        return sp.run([ART, *args], cwd=cwd or ROOT, capture_output=True, text=True, env=env)

    def test_help(self):
        out = sp.check_output([ART, '--help'], text=True)
        self.assertIn('craft', out)
        self.assertIn('thumbs', out)
        self.assertIn('vfx', out)
        self.assertIn('interior', out)

    def test_craft_layers_crop_color_text_and_png_export(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            base = tmp / 'base.png'
            over = tmp / 'over.png'
            doc = tmp / 'doc.json'
            export = tmp / 'out.png'
            painted = tmp / 'paint.png'
            self.assertEqual(self.run_art('craft', 'new', '--size', '64x32', '--out', str(doc)).returncode, 0)
            # Create source images through the VFX/craft path: generate then resize.
            sheet = tmp / 'sheet.png'
            gen = self.run_art('vfx', 'gen', '--kind', 'flash', '--color', '#33aaff', '--seed', '2', '--out', str(sheet))
            self.assertEqual(gen.returncode, 0, gen.stderr)
            self.assertEqual(self.run_art('craft', 'resize', str(sheet), '--size', '64x32', '--out', str(base)).returncode, 0)
            self.assertEqual(self.run_art('craft', 'crop', str(base), '--x', '0', '--y', '0', '--w', '16', '--h', '16',
                                          '--out', str(over)).returncode, 0)
            self.assertEqual(self.run_art('craft', 'add', str(doc), '--name', 'base', '--image', str(base)).returncode, 0)
            self.assertEqual(self.run_art('craft', 'add', str(doc), '--name', 'over', '--image', str(over),
                                          '--x', '4', '--y', '4').returncode, 0)
            self.assertEqual(self.run_art('craft', 'export', str(doc), '--out', str(export)).returncode, 0)
            color = self.run_art('craft', 'color', str(export), '--brightness', '1.1', '--contrast', '1.05',
                                 '--saturation', '1.2', '--out', str(painted))
            self.assertEqual(color.returncode, 0, color.stderr)
            text = self.run_art('craft', 'text', str(painted), '--text', 'LAB', '--x', '2', '--y', '2',
                                '--scale', '2', '--color', '#ffffff', '--out', str(tmp / 'title.png'))
            self.assertEqual(text.returncode, 0, text.stderr)
            self.assertTrue((tmp / 'title.png').is_file())

    def test_thumbnail_brief_guard_compare_and_dry_run(self):
        brief = json.loads(sp.check_output([ART, 'thumbs', 'brief', '--name', 'Jump Lab',
                                            '--kind', 'icon', '--genre', 'obby', '--n', '2']))
        self.assertTrue(brief['ok'])
        self.assertEqual(len(brief['prompts']), 2)
        self.assertIn('512x512', brief['prompts'][0])
        blocked = self.run_art('thumbs', 'brief', '--name', 'Pokemon', '--kind', 'icon')
        self.assertNotEqual(blocked.returncode, 0)
        guard = json.loads(sp.check_output([ART, 'thumbs', 'guard', '--text', 'original jumper']))
        self.assertTrue(guard['ok'])
        compare = json.loads(sp.check_output([
            ART, 'thumbs', 'compare', '--imp-a', '12000', '--plays-a', '180',
            '--imp-b', '10000', '--plays-b', '700', '--days', '7']))
        self.assertIn(compare['status'], ('validated', 'refuted', 'testing'))
        dry = json.loads(sp.check_output([
            ART, 'thumbs', 'generate', '--name', 'Jump Lab', '--kind', 'thumbnail', '--dry-run']))
        self.assertTrue(dry['ok'])
        live = self.run_art('thumbs', 'generate', '--name', 'Jump Lab', '--kind', 'icon',
                            '--live', '--out', 'nope.png', env={**os.environ, 'GEMINI_API_KEY': '', 'OPENAI_API_KEY': ''})
        self.assertNotEqual(live.returncode, 0)

    def test_vfx_gen_and_check(self):
        with tempfile.TemporaryDirectory() as tmp:
            sheet = Path(tmp) / 'burst.png'
            gen = self.run_art('vfx', 'gen', '--kind', 'burst', '--color', '#ffb400', '--seed', '1', '--out', str(sheet))
            self.assertEqual(gen.returncode, 0, gen.stderr)
            report = json.loads(gen.stdout)
            self.assertIn('ok', report)
            check = self.run_art('vfx', 'check', str(sheet), '--mode', 'oneshot')
            self.assertEqual(check.returncode, 0, check.stderr + check.stdout)
            self.assertTrue(json.loads(check.stdout)['ok'])

    def test_vfx_chain_presets_and_exports(self):
        presets = json.loads(sp.check_output([ART, 'vfx', 'presets']))
        ids = [item['id'] for item in presets['presets']]
        self.assertEqual(ids, ['lift-beam', 'plasma', 'tracer', 'reentry', 'glassing', 'shield'])
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            for preset in ids:
                out = tmp / preset
                gen = self.run_art('vfx', 'chain', '--preset', preset, '--seed', '2', '--out', str(out))
                self.assertEqual(gen.returncode, 0, gen.stderr + gen.stdout)
                report = json.loads(gen.stdout)
                self.assertTrue(report['ok'])
                self.assertEqual(report['preset'], preset)
                self.assertTrue((out / 'flipbook.png').is_file())
                self.assertTrue((out / 'preview.png').is_file())
                roblox = json.loads((out / 'roblox.json').read_text())
                self.assertEqual(roblox['FlipbookLayout'], 'Grid4x4')
                self.assertGreater(report['zoom']['far'], 0.03)
            again = self.run_art('vfx', 'chain', '--preset', 'tracer', '--seed', '2', '--out', str(tmp / 'tracer-b'))
            self.assertEqual(again.returncode, 0, again.stderr)
            self.assertEqual((tmp / 'tracer' / 'effect.json').read_text(),
                             (tmp / 'tracer-b' / 'effect.json').read_text().replace(str(tmp / 'tracer-b'), str(tmp / 'tracer')))

    def test_interior_generator_is_deterministic(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            first = tmp / 'a'
            second = tmp / 'b'
            gen = self.run_art('interior', 'gen', '--seed', '7', '--rooms', '8', '--out', str(first))
            self.assertEqual(gen.returncode, 0, gen.stderr + gen.stdout)
            plan = json.loads(gen.stdout)
            kinds = {room['kind'] for room in plan['graph']}
            self.assertEqual(plan['rooms'], 8)
            self.assertTrue({'hangar', 'corridor', 'engineering', 'bridge', 'reactor'} <= kinds)
            for name in ('interior.json', 'interior.obj', 'interior.gltf', 'interior.bin', 'plan.svg', 'plan.png'):
                self.assertTrue((first / name).is_file(), name)
            self.assertIn('<svg', (first / 'plan.svg').read_text())
            self.assertTrue((first / 'interior.obj').read_text().startswith('# Périgée'))
            check = self.run_art('interior', 'check', str(first / 'interior.json'))
            self.assertEqual(check.returncode, 0, check.stderr + check.stdout)
            self.assertTrue(json.loads(check.stdout)['ok'])
            again = self.run_art('interior', 'gen', '--seed', '7', '--rooms', '8', '--out', str(second))
            self.assertEqual(again.returncode, 0, again.stderr)
            self.assertEqual((first / 'interior.json').read_text(), (second / 'interior.json').read_text())
            bad = self.run_art('interior', 'gen', '--seed', '1', '--rooms', '5', '--out', str(tmp / 'bad'))
            self.assertNotEqual(bad.returncode, 0)


if __name__ == '__main__':
    unittest.main()
