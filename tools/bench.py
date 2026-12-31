#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare standalone Blood and Rust programs. Refuse timing on any mismatch."""
import argparse
import hashlib
import json
import math
import os
import platform
import statistics as stats
import subprocess as sp
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build'
UPSTREAM = 'a00f0eb849499ad604bdab700d1cd259e004e2df'
CASES = {'fixed_sim': 10_000_000, 'grass_pack': 4_194_304}
RFLAGS = ['--edition', '2021', '-C', 'opt-level=3', '-C', 'target-cpu=native',
          '-C', 'overflow-checks=yes']
BFLAGS = ['--release', '--opt', '3']


def measure_checked(binary, cwd, args, expected):
    start = time.perf_counter_ns()
    run = sp.run([binary, *args], cwd=cwd, stdout=sp.PIPE, check=True, timeout=90)
    elapsed = (time.perf_counter_ns() - start) / 1e6
    if run.stdout != expected:
        raise ValueError(f'{binary.name} {args} output mismatch: {run.stdout[:160]!r}')
    return elapsed


def interleave(measure, pairs, warmups):
    samples = {'rust': [], 'blood': []}
    for i in range(warmups + pairs):
        for lang in (('rust', 'blood') if i % 2 == 0 else ('blood', 'rust')):
            elapsed = measure(lang)
            if i >= warmups:
                samples[lang].append(elapsed)
    return samples


def summary(samples):
    rust, blood = samples['rust'], samples['blood']
    if not rust or len(rust) != len(blood) or min(rust + blood) <= 0:
        raise ValueError('Expected paired, positive elapsed times')
    ratio = stats.median(r / b for r, b in zip(rust, blood))
    out = {'paired_rust_over_blood': round(ratio, 5),
           'median_change_pct': round(100 * (stats.median(blood) / stats.median(rust) - 1), 3)}
    for lang, values in samples.items():
        median = stats.median(values)
        out[lang] = {
            'median_ms': round(median, 6),
            'mad_ms': round(stats.median(abs(x - median) for x in values), 6),
            'p95_ms': sorted(values)[math.ceil(.95 * len(values)) - 1]
        }
    return out


def build(name, flags):
    folder = ROOT / 'modules' / name
    rust, blood = folder / 'rust', folder / 'blood'
    tests = OUT / (name + '-tests')
    bins = {lang: OUT / f'{name}-{lang}' for lang in ('rust', 'blood')}
    env = dict(os.environ, BLOOD_CPU='native', BLOOD_OFFLINE='1',
               BLOOD_TOOLCHAIN=os.environ.get('BLOOD_TOOLCHAIN', '0.0.26'))
    sp.run(['rustc', *flags, '--test', 'main.rs', '-o', tests], cwd=rust, check=True)
    sp.run([tests], cwd=folder, check=True)
    sp.run(['rustc', *flags, 'main.rs', '-o', bins['rust']], cwd=rust, check=True)
    for args in [['check'], ['test'], ['test', '--engine', 'native', '--release'],
                 ['build', name + '.main', *BFLAGS, '-o', bins['blood']]]:
        sp.run(['blood', *args], cwd=blood, env=env, check=True)
    # Check short vectors and long-workload results before the first warm-up.
    for args, filename in (([], 'expected.txt'), (['bench'], 'bench.txt')):
        expected = (folder / filename).read_bytes()
        for exe in bins.values():
            measure_checked(exe, folder, args, expected)
    print(f'{name}: parity OK', flush=True)
    return bins


def metadata(flags):
    def version(program):
        return sp.check_output([program, '--version'], text=True).splitlines()[0]
    cpu = platform.machine()
    if Path('/proc/cpuinfo').is_file():
        for line in Path('/proc/cpuinfo').read_text().splitlines():
            if line.startswith('model name'):
                cpu = line.partition(':')[2].strip()
                break
    return {'upstream': UPSTREAM, 'os': platform.system(), 'cpu': cpu,
            'rustc': version('rustc'), 'blood': version('blood'),
            'clang': version(os.environ.get('BLOOD_CC', 'clang')),
            'rust_flags': flags, 'blood_flags': BFLAGS, 'blood_cpu': 'native'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-only', action='store_true')
    parser.add_argument('--pairs', type=int, default=20)
    parser.add_argument('--warmups', type=int, default=3)
    parser.add_argument('--output', type=Path, default=OUT / 'bench.json')
    parser.add_argument('--pin', type=int, help='Linux CPU for both timed processes')
    parser.add_argument('--rust-release', action='store_true',
                        help='Use normal Rust release integer arithmetic instead of matching Blood checked arithmetic')
    args = parser.parse_args()
    if args.pairs < 6 or args.pairs % 2 or args.warmups < 1:
        parser.error('Use an even number of at least six pairs and at least one warm-up pair.')
    OUT.mkdir(exist_ok=True)
    flags = RFLAGS[:-2] if args.rust_release else RFLAGS
    os.environ.setdefault('BLOOD_TOOLCHAIN', '0.0.26')
    info = metadata(flags)
    if not info['blood'].startswith('blood 0.0.26 '):
        parser.error('Use the pinned Blood 0.0.26 release')
    binaries = {name: build(name, flags) for name in CASES}
    if args.check_only:
        return
    if args.pin is not None:
        os.sched_setaffinity(0, {args.pin})
    report = {'environment': info, 'scope': 'process wall time, includes startup and checksum',
              'pairs': args.pairs, 'warmup_pairs': args.warmups,
              'logical_cpu': args.pin, 'cases': {}}
    for name, count in CASES.items():
        folder = ROOT / 'modules' / name
        expected = (folder / 'bench.txt').read_bytes()

        def run(lang):
            return measure_checked(binaries[name][lang], folder, ['bench'], expected)

        samples = interleave(run, args.pairs, args.warmups)
        result = summary(samples)
        print(name, json.dumps(result), flush=True)
        report['cases'][name] = {
            'iterations': count, 'output': expected.decode().strip(),
            'binary_bytes': {k: v.stat().st_size for k, v in binaries[name].items()},
            'sources_sha256': {str(p.relative_to(folder)): hashlib.sha256(p.read_bytes()).hexdigest()
                               for p in sorted(folder.rglob('*')) if p.is_file()
                               and p.suffix in {'.blood', '.rs', '.txt', '.hex'}},
            'samples_ms': samples, **result}
    args.output.parent.mkdir(exist_ok=True, parents=True)
    tmp = args.output.with_suffix('.tmp')
    tmp.write_text(json.dumps(report, indent=2) + '\n')
    tmp.replace(args.output)


if __name__ == '__main__':
    main()
