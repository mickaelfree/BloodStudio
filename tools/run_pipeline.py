#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build a Jump Lab agent copy with Rojo and playtest it with Lune."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / 'build' / 'tools'


def tool(name, env_name):
    explicit = os.environ.get(env_name)
    if explicit:
        return explicit
    bundled = TOOLS / name
    if bundled.is_file():
        return str(bundled)
    found = shutil.which(name)
    if not found:
        raise SystemExit(f'{name} is missing. Run: bash tools/install-rojo-lune.sh build/tools')
    return found


def main():
    rojo = tool('rojo', 'ROJO_BIN')
    lune = tool('lune', 'LUNE_BIN')
    env = dict(os.environ, ROJO_BIN=rojo, LUNE_BIN=lune)
    with tempfile.TemporaryDirectory(prefix='bloodstudio-pipeline-') as tmp:
        project = Path(tmp) / 'JumpLab'
        shutil.copytree(ROOT / 'examples' / 'JumpLab', project,
                        ignore=shutil.ignore_patterns('build', '.bloodstudio'))
        cli = ['node', str(ROOT / 'agents' / 'bloodstudio.mjs')]
        subprocess.run(cli + ['fork', 'scout', '--project', str(project)], check=True, env=env,
                       capture_output=True, text=True)
        built = subprocess.run(cli + ['build', '--workspace', 'scout', '--project', str(project), '--rojo', rojo],
                               check=True, env=env, capture_output=True, text=True)
        report = json.loads(built.stdout)
        if report.get('path') != 'build/BloodStudio.rbxl':
            raise SystemExit('build did not produce the expected place')
        played = subprocess.run(cli + ['playtest', '--workspace', 'scout', '--project', str(project)],
                                check=True, env=env, capture_output=True, text=True)
        play = json.loads(played.stdout)
        verdict = play.get('playtest', play)
        if not verdict.get('ok'):
            raise SystemExit('playtest failed: ' + played.stdout)
        print(json.dumps({'build': report, 'playtest': play}, indent=2))


if __name__ == '__main__':
    sys.exit(main())
