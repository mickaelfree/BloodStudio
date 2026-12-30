#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Collect Rustudio CLI startup/load timings on freshly generated public scenes."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import statistics
import subprocess as sp
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rustudio', type=Path, help='Actual Rustudio executable, not a launcher')
    parser.add_argument('--api', type=Path, help='Optional path to the API dump')
    parser.add_argument('--output', type=Path, default=ROOT / 'build' / 'rustudio-load.json')
    args = parser.parse_args()
    exe = args.rustudio.resolve(strict=True)
    entry = ROOT / 'build' / 'bloodstudio'
    report = {
        'scope': 'Installed Rustudio --stats wall time including startup. No rendering, no play.',
        'rustudio_sha256': hashlib.sha256(exe.read_bytes()).hexdigest(),
        'api_sha256': hashlib.sha256(args.api.read_bytes()).hexdigest() if args.api else None,
        'excluded_warmups': 2, 'cases': []
    }
    with tempfile.TemporaryDirectory() as tmp:
        env = dict(os.environ, HOME=tmp, RUSTUDIO_NO_ADDONS='1', RUSTUDIO_NO_PLUGINS='1',
                   RUSTUDIO_DETERMINISTIC='1')
        for area in ('CONFIG', 'CACHE', 'DATA', 'STATE'):
            env[f'XDG_{area}_HOME'] = tmp + '/' + area.lower()
        if args.api:
            env['RUSTUDIO_API_DUMP'] = str(args.api.resolve(strict=True))
        for count in (3, 300, 3000):
            script = ''.join(f'add Block{i} {i%100} 0 {i//100} 1 1 1\n' for i in range(count))
            data = sp.check_output([entry, '--export', '-'], input=script.encode(), timeout=30)
            place = Path(tmp) / 'grid.rbxlx'
            place.write_bytes(data)
            expected = {'Workspace': 1, 'Part': count}
            parsed = json.loads(sp.check_output([entry, '--stats', place], timeout=30))
            if parsed['classes'] != expected:
                raise ValueError('Blood class counts disagree with fixture')
            samples = []
            for i in range(12):
                start = time.perf_counter_ns()
                proc = sp.run([exe, '--stats', place], cwd=tmp, env=env, capture_output=True,
                              text=True, timeout=60, check=True)
                elapsed = (time.perf_counter_ns() - start) / 1e6
                for name, n in expected.items():
                    if not re.search(rf'(?m)^\s*{n}\s+{name}\s*$', proc.stdout + proc.stderr):
                        raise ValueError(f'Rustudio did not import {n} {name} objects')
                if i >= 2:
                    samples.append(elapsed)
            report['cases'].append(dict(parts=count, bytes=len(data), samples_ms=samples,
                                        median_ms=statistics.median(samples),
                                        input_sha256=hashlib.sha256(data).hexdigest()))
            print(count, statistics.median(samples), 'ms', flush=True)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
