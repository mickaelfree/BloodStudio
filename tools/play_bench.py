#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Measure isolated, local Rustudio Play processes. Only pass trusted places.

Run with Python 3.10+ and Rustudio on PATH. The engine executes scripts.
Use a trusted local copy. The fresh HOME directories isolate preferences,
not the filesystem or network. No game output is included in the report.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import shutil
import statistics
import subprocess
import tempfile
import time


def available():
    return int(next(line.split()[1] for line in Path('/proc/meminfo').read_text().splitlines()
                    if line.startswith("MemAvailable:"))) / 1024


def play(runner, place):
    with tempfile.TemporaryDirectory() as home:
        target = Path(home) / "result.json"
        env = dict(HOME=home, XDG_DATA_HOME=home + '/data', XDG_CONFIG_HOME=home + '/config',
                   XDG_CACHE_HOME=home + '/cache', PATH=os.defpath, LANG="C.UTF-8")
        cmd = [runner, place, '--no-render', '--play-only', '--no-plugins', '--no-addons',
               '--fixed-dt', '1/60', '--from-play', '--seconds', '3', '--fail-on-error',
               '--result', target]
        t0 = time.perf_counter()
        proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                              env=env, cwd=home, timeout=60)
        elapsed = (time.perf_counter() - t0) * 1000
        if proc.returncode:
            raise RuntimeError(f"Play failed with exit code {proc.returncode}. No sample recorded.")
        result = json.loads(target.read_text())
        if (result['state'] != 'play' or result['errors'] or result['ended'] != 'seconds'
                or result['frames']['count'] != 180):
            raise RuntimeError("Unexpected frame count, errors or incomplete Play session")
        return dict(wall_ms=elapsed, warnings=result['warnings'], frames=result['frames'],
                    peak_mib=result['process']['peak_rss_mb'], cpu_s=result['process']['cpu_s'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('place', type=lambda p: Path(p).resolve(strict=True))
    parser.add_argument('--rustudio', default='rustudio')
    parser.add_argument('--output', type=Path, default=Path("build/play.json"))
    parser.add_argument('--max-workers', choices=[1, 2, 4], type=int, default=1)
    args = parser.parse_args()
    runner = shutil.which(args.rustudio)
    if not runner:
        parser.error('Rustudio not found')
    runner = str(Path(runner).resolve())
    if available() < 4096:
        parser.error('Insufficient memory for the warm-up')
    peak = play(runner, args.place)['peak_mib']
    rows = []
    for workers in (1, 2, 4):
        if workers > args.max_workers:
            break
        waves, samples = [], []
        with ThreadPoolExecutor(max_workers=workers) as pool:
            for _ in range(8 // workers):
                if available() < 4096 + workers * max(512, peak * 1.6):
                    raise RuntimeError('Memory guard stopped Play')
                start = time.perf_counter()
                batch = list(pool.map(lambda _: play(runner, args.place), range(workers)))
                waves.append((time.perf_counter() - start) * 1000)
                samples.extend(batch)
                peak = max(peak, *(s['peak_mib'] for s in batch))
                time.sleep(.15)
        row = dict(workers=workers, samples=samples, waves_ms=waves,
                   p50_ms=statistics.median(s['wall_ms'] for s in samples),
                   p95_ms=max(s['wall_ms'] for s in samples),
                   peak_mib=max(s['peak_mib'] for s in samples),
                   throughput_per_s=len(samples)*1000/sum(waves))
        print({k: v for k, v in row.items() if k != 'samples'}, flush=True)
        rows.append(row)
        args.output.parent.mkdir(exist_ok=True, parents=True)
        args.output.write_text(json.dumps(rows, indent=2) + '\n')


if __name__ == '__main__':
    main()
