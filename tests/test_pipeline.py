# SPDX-License-Identifier: GPL-3.0-only
import json
import os
import shutil
import subprocess as sp
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / 'build' / 'tools'


def tool(name, env_name):
    explicit = os.environ.get(env_name)
    if explicit and Path(explicit).exists():
        return explicit
    bundled = TOOLS / name
    if bundled.is_file():
        return str(bundled)
    return shutil.which(name)


@unittest.skipUnless(tool('rojo', 'ROJO_BIN') and tool('lune', 'LUNE_BIN'),
                     'install Rojo and Lune with make tools')
class PipelineTests(unittest.TestCase):
    def test_agent_copy_build_and_lune_playtest(self):
        rojo = tool('rojo', 'ROJO_BIN')
        lune = tool('lune', 'LUNE_BIN')
        env = dict(os.environ, ROJO_BIN=rojo, LUNE_BIN=lune)
        with tempfile.TemporaryDirectory() as tmp:
            project = Path(tmp) / 'JumpLab'
            shutil.copytree(ROOT / 'examples' / 'JumpLab', project,
                            ignore=shutil.ignore_patterns('build', '.bloodstudio'))
            cli = ['node', str(ROOT / 'agents' / 'bloodstudio.mjs'), '--project', str(project)]
            sp.run(cli + ['fork', 'scout'], check=True, env=env, capture_output=True)
            built = json.loads(sp.check_output(cli + ['build', '--workspace', 'scout', '--rojo', rojo], env=env))
            self.assertEqual(built['path'], 'build/BloodStudio.rbxl')
            self.assertGreaterEqual(built['instances'], 9)
            played = json.loads(sp.check_output(cli + ['playtest', '--workspace', 'scout'], env=env))
            self.assertTrue(played['playtest']['ok'])
            self.assertEqual(played['playtest']['jumpHeight'], 8)

    def test_install_script_is_pinned(self):
        text = (ROOT / 'tools' / 'install-rojo-lune.sh').read_text()
        self.assertIn('rojo_version=7.7.1', text)
        self.assertIn('lune_version=0.11.2', text)
        self.assertIn('00feb4fa0829a1dd72b49df2639da519a352bfe13cadcd83969e2ba2bb5693c4', text)
        self.assertIn('319d7ffaca3a0c18ce3bea918f05a9c4d92baec66b9dde4b497d528bdead6b7e', text)


if __name__ == '__main__':
    unittest.main()
