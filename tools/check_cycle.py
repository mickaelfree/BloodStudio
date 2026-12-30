#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay saved edits in a temporary copy of a trusted Rojo project.

Each --variant takes the edited file, a text file containing the Unix start
time in nanoseconds, and the expected whitespace-separated Lune test output.
Preserve the edit's original mtime. The interval to that mtime is recorded
once per variant and reused as metadata. No AI calls occur during replay.

The postprocessor is a Lune script taking input and output .rbxl paths. The
final CLIs have different internals but must return the same ModuleScript
count. Only use projects and scripts you trust. A copy is not a sandbox.
"""
import argparse
import json
import math
import os
from pathlib import Path
import shutil
import statistics
import subprocess
import tempfile
from time import perf_counter_ns

if __package__:
    from .parallel_bench import matches
else:
    from parallel_bench import matches

TOOLS = {'bloodstudio': '--classes', 'rustudio': '--stats'}
METRICS = ('edit_ms', 'test_ms', 'rojo_ms', 'post_ms', 'build_ms', 'inspect_ms', 'total_ms')


def variant_data(snapshot, start_file, expected):
    snapshot = Path(snapshot)
    interval = snapshot.stat().st_mtime_ns - int(Path(start_file).read_text().strip())
    if interval < 0 or not expected.split():
        raise ValueError('Invalid edit timestamp or empty test expectation')
    return snapshot.read_bytes(), interval / 1e6, expected.split()


def run(project, env, *args):
    result = subprocess.run(args, cwd=project, env=env, stdin=subprocess.DEVNULL,
                            capture_output=True, timeout=90, check=True)
    return result.stdout.decode('utf-8')


def cycle(args, project, env, baseline, variant, tool):
    edited, ai_ms, expected = variant
    target = project / args.target
    raw, checked = project / 'raw.rbxl', project / 'checked.rbxl'
    # Restore the baseline and remove stale artifacts outside the timed interval.
    target.write_bytes(baseline)
    for artifact in (raw, checked):
        artifact.unlink(missing_ok=True)
    start = perf_counter_ns()
    target.write_bytes(edited)
    edit = perf_counter_ns()
    if run(project, env, args.lune, 'run', args.test).split() != expected:
        raise ValueError('Lune test output mismatch')
    test = perf_counter_ns()
    run(project, env, args.rojo, 'build', args.manifest, '-o', raw.name)
    if not raw.stat().st_size:
        raise ValueError('Empty build')
    build = perf_counter_ns()
    run(project, env, args.lune, 'run', args.post, raw.name, checked.name)
    if not checked.stat().st_size:
        raise ValueError('Empty postprocessed build')
    post = perf_counter_ns()
    output = run(project, env, getattr(args, tool), TOOLS[tool], checked.name)
    if not matches(tool, TOOLS[tool], output, {'ModuleScript': args.expected_modules}):
        raise ValueError(f'{tool} ModuleScript count mismatch')
    end = perf_counter_ns()
    return dict(tool=tool, success=True, ai_ms=ai_ms, edit_ms=(edit-start)/1e6,
                test_ms=(test-edit)/1e6, rojo_ms=(build-test)/1e6,
                post_ms=(post-build)/1e6, build_ms=(post-test)/1e6,
                inspect_ms=(end-post)/1e6, total_ms=(end-start)/1e6)


def summary(rows):
    result = {}
    for tool in TOOLS:
        samples = [r for r in rows if r['tool'] == tool]
        result[tool] = {'n': len(samples)}
        for key in METRICS:
            values = sorted(r[key] for r in samples)
            result[tool][key] = dict(p50=statistics.median(values),
                                     p95=values[math.ceil(0.95 * len(values)) - 1])
    return result


def benchmark(args, temp):
    project = temp / 'project'
    shutil.copytree(args.project, project)
    home = temp / 'home'
    home.mkdir()
    env = dict(PATH=os.environ['PATH'], HOME=str(home), TMPDIR=str(home),
               LANG='C.UTF-8', RUSTUDIO_NO_ADDONS='1', RUSTUDIO_NO_PLUGINS='1',
               RUSTUDIO_DETERMINISTIC='1')
    if args.api:
        env['RUSTUDIO_API_DUMP'] = str(args.api.resolve(strict=True))
    baseline = (project / args.target).read_bytes()
    rows = []
    for index, files in enumerate(args.variant, start=1):
        variant = variant_data(*files)
        if variant[0] == baseline:
            raise ValueError('Variant matches the baseline')
        for pair in range(args.pairs + 1):
            order = list(TOOLS)
            if (pair + index) % 2:
                order.reverse()
            for position, tool in enumerate(order, start=1):
                row = cycle(args, project, env, baseline, variant, tool)
                if pair:
                    rows.append(dict(variant=index, pair=pair, order=position, **row))
    return dict(method=dict(pairs_per_variant=args.pairs, warmups_per_tool_per_variant=1,
                            variants=len(args.variant), tools=TOOLS,
                            order='alternating pairs, one process at a time',
                            ai_ms='one saved edit interval per variant, excluded from total_ms',
                            total_ms='wall clock including validation, excluding reset and cleanup',
                            build_ms='rojo_ms + post_ms',
                            p50='median', p95='nearest rank'),
                samples=rows, summary=summary(rows))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, required=True)
    for name in ('target', 'manifest', 'test', 'post'):
        parser.add_argument('--' + name, type=Path, required=True, help='Project-relative path')
    parser.add_argument('--variant', nargs=3, action='append', required=True,
                        metavar=('SNAPSHOT', 'START_NS_FILE', 'EXPECTED_STDOUT'))
    parser.add_argument('--expected-modules', type=int, required=True)
    parser.add_argument('--pairs', type=int, default=10)
    parser.add_argument('--output', type=Path, required=True, help='New JSON file outside project')
    parser.add_argument('--api', type=Path, help='Rustudio API dump')
    for exe in ('lune', 'rojo', *TOOLS):
        parser.add_argument('--' + exe, default=exe, help='Executable, preferably a native binary')
    args = parser.parse_args()
    if args.pairs <= 0 or args.expected_modules <= 0:
        parser.error('Pair and module counts must be positive')
    for path in (args.target, args.manifest, args.test, args.post):
        if path.is_absolute() or '..' in path.parts or not (args.project / path).is_file():
            parser.error('Expected an existing project-relative file')
    if args.output.exists() or args.output.resolve().is_relative_to(args.project.resolve()):
        parser.error('Output must be a new path outside the project')
    for name in ('lune', 'rojo', *TOOLS):
        binary = shutil.which(getattr(args, name))
        if not binary:
            parser.error(f'Missing executable for {name}')
        setattr(args, name, os.path.abspath(binary))
    with tempfile.TemporaryDirectory() as temp:
        report = benchmark(args, Path(temp))
    with args.output.open('x') as out:
        json.dump(report, out, indent=2)
        out.write('\n')


if __name__ == '__main__':
    main()
