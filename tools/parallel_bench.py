#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Linux batch capacity for read-only file analysis. Run after make studio.

python3 tools/parallel_bench.py /path/to/rustudio --api /path/to/api-dump.json
Optional: --private-place FILE.rbxl --expected-modules N. The report omits
private file names, hashes, class counts, paths and command output.

Each worker starts a fresh CLI for each request. It is not an AI agent or a
running game. The two programs answer the same count query with different
internal work. Rustudio loads a document and adds services. BloodStudio scans
XML or reads binary INST chunks. These times cannot predict full-editor speed.
"""
import argparse
import json
import math
import os
from pathlib import Path
import re
import signal
import statistics
import subprocess as sp
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
# A tiny native parent keeps Python's resident memory out of the wait4
# high-water mark. All parents wait for EOF on a single shared starting pipe.
METER = r"""
#define _GNU_SOURCE
#include <sys/wait.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <spawn.h>
extern char **environ;
static long long stamp(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) exit(2);
    return 1000000000LL * t.tv_sec + t.tv_nsec;
}
int main(int argc, char **argv) {
    if (argc != 5) return 2;
    int count = atoi(argv[1]);
    if (count < 1 || count > 16) return 2;
    if (nice(8) == -1) return 3;
    char c;
    if (write(1, "R", 1) != 1 || read(0, &c, 1) != 0) return 4;
    for (int i=0; i<count; i++) {
        char out[32];
        snprintf(out, sizeof out, "%d.out", i);
        posix_spawn_file_actions_t actions;
        if (posix_spawn_file_actions_init(&actions) ||
            posix_spawn_file_actions_addopen(&actions, 1, out, O_WRONLY|O_CREAT|O_TRUNC, 0600))
            return 5;
        int status;
        struct rusage usage;
        pid_t pid;
        long long start = stamp();
        if (posix_spawn(&pid, argv[2], &actions, NULL, argv+2, environ)) return 6;
        posix_spawn_file_actions_destroy(&actions);
        if (wait4(pid, &status, 0, &usage) != pid) return 7;
        long long end = stamp();
        printf("%lld %lld %ld %d\n", start, end, usage.ru_maxrss,
               WIFEXITED(status) && WEXITSTATUS(status) == 0);
    }
    return 0;
}
"""


def compile_meter(root):
    sp.run(['cc', '-O2', '-Wall', '-x', 'c', '-', '-o', root / 'meter'],
           input=METER.encode(), check=True, timeout=30)


def matches(tool, option, output, expected):
    if tool == 'rustudio':
        for name, count in expected.items():
            hits = re.findall(rf'(?m)^[ \t]*(\d+)[ \t]+{re.escape(name)}[ \t]*$', output)
            if hits != [str(count)]:
                return False
        return True
    try:
        report = json.loads(output)
        if option == '--classes':
            return sum(t['instances'] for t in report['types']
                       if t['name'] == 'ModuleScript') == expected['ModuleScript']
        return report['classes'] == expected
    except (ValueError, KeyError, TypeError):
        return False


def wave(root, tool, exe, option, path, expected, workers, count, api):
    read_fd, write_fd = os.pipe()
    jobs = []
    results = []
    try:
        for index in range(workers):
            home = root / tool / str(index)
            home.mkdir(parents=True, exist_ok=True)
            env = dict(PATH=os.environ['PATH'], HOME=str(home), TMPDIR=str(home),
                       RUSTUDIO_NO_ADDONS='1', RUSTUDIO_NO_PLUGINS='1',
                       RUSTUDIO_DETERMINISTIC='1', LANG='C.UTF-8')
            for area in ('CONFIG', 'CACHE', 'DATA', 'STATE'):
                env[f'XDG_{area}_HOME'] = str(home / area.lower())
            if api and tool == 'rustudio':
                env['RUSTUDIO_API_DUMP'] = str(api)
            proc = sp.Popen([root / 'meter', str(count), exe, option, path],
                            stdin=read_fd, stdout=sp.PIPE, stderr=sp.DEVNULL,
                            start_new_session=True, env=env, cwd=home)
            jobs.append((proc, home))
        for proc, _ in jobs:
            if proc.stdout.read(1) != b'R':
                raise RuntimeError('Worker startup failed')
        os.close(write_fd)
        write_fd = None
        deadline = time.monotonic() + 30
        for proc, home in jobs:
            proc.wait(timeout=max(0.01, deadline - time.monotonic()))
            lines = proc.stdout.read().splitlines()
            if proc.returncode or len(lines) != count:
                raise RuntimeError('Native meter failed')
            for i, line in enumerate(lines):
                start, end, rss, ok = map(int, line.split())
                text = (home / f'{i}.out').read_text(errors='replace')
                results.append((start, end, rss, bool(ok) and matches(tool, option, text, expected)))
        return results
    finally:
        os.close(read_fd)
        for proc, _ in jobs:
            if proc.poll() is None:
                try:
                    os.killpg(proc.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                proc.wait()
            proc.stdout.close()
        if write_fd is not None:
            os.close(write_fd)


def summarize(waves):
    all_runs = [row for batch in waves for row in batch]
    good = [row for row in all_runs if row[3]]
    latency = [(end - start) / 1e6 for start, end, _, _ in good]
    rss = [row[2] for row in all_runs]
    spans = [(max(r[1] for r in batch) - min(r[0] for r in batch)) / 1e6 for batch in waves]
    return dict(samples=len(all_runs), successes=len(good),
                p50_ms=round(statistics.median(latency), 4) if good else None,
                p95_ms=round(sorted(latency)[math.ceil(.95 * len(good)) - 1], 4) if good else None,
                throughput_per_s=round(1000 * len(good) / sum(spans), 2),
                peak_rss_mib=round(max(rss) / 1024, 3),
                median_rss_mib=round(statistics.median(rss) / 1024, 3),
                wall_ms=round(sum(spans), 4), wave_ms=spans, successful_ms=latency,
                child_peak_kib=rss)


def fits(workers, peak_kib, available_mib):
    # Conservative admission estimate, not a hard memory cap. RSS can include shared pages.
    estimated_mib = workers * (8 + 1.5 * peak_kib / 1024)
    return estimated_mib <= 1536 and available_mib >= 4096 + estimated_mib


def available_mib():
    line = next(s for s in Path('/proc/meminfo').read_text().splitlines() if s.startswith('MemAvailable:'))
    return int(line.split()[1]) / 1024


def cases(args, root):
    if args.private_place:
        yield 'binary_private', args.private_place.resolve(strict=True), {'ModuleScript': args.expected_modules}
    for size in (300, 3000):
        commands = ''.join(f'add Block{i} {i%100} 0 {i//100} 1 1 1\n' for i in range(size))
        path = root / f'grid-{size}.rbxlx'
        path.write_bytes(sp.check_output([args.blood, '--export', '-'], input=commands.encode(), timeout=20))
        yield f'xml_{size}', path, {'Part': size, 'Workspace': 1}


def benchmark(args, root):
    compile_meter(root)
    report = {
        'method': {
            'platform': 'Linux', 'logical_cpus_available': len(os.sched_getaffinity(0)),
            'scope': 'Shared count query, different internals. No rendering, game execution or AI agents.',
            'worker': 'One native worker launches one fresh CLI at a time at nice +8.',
            'tools': 'Rustudio --stats loads documents. BloodStudio --stats scans XML, --classes decodes INST.',
            'validation': 'Exact Part and Workspace counts for XML, expected ModuleScript count for optional binary.',
            'timing': 'CLOCK_MONOTONIC from posix_spawn to wait4 per child. Success median and nearest-rank p95.',
            'throughput': 'Successful requests per second over summed wave spans. Excludes parsing results and pauses.',
            'memory': 'Per-child wait4 ru_maxrss in KiB. Summary in MiB. Shared pages may repeat across children.',
            'warmups_per_case_tool': 1, 'requests_per_wave': 16,
            'order': 'Paired waves reverse order each time, 60 ms between waves.'
        }, 'rows': [], 'skipped': []
    }
    for name, path, expected in cases(args, root):
        tools = {'bloodstudio': (args.blood, '--classes' if name == 'binary_private' else '--stats'),
                 'rustudio': (args.rustudio, '--stats')}
        peak = 0
        for tool, (exe, flag) in tools.items():
            if not fits(1, peak, available_mib()):
                raise RuntimeError('Insufficient memory for initial validation')
            run = wave(root, tool, exe, flag, path, expected, 1, 1, args.api)[0]
            if not run[3]:
                raise RuntimeError(f'{name} {tool} failed initial count validation')
            peak = max(peak, run[2])
        for workers in (1, 2, 4, 8, 16):
            batches = {tool: [] for tool in tools}
            for i in range(args.waves):
                for tool in (list(tools) if i % 2 == 0 else list(reversed(tools))):
                    if not fits(workers, peak, available_mib()):
                        break
                    exe, flag = tools[tool]
                    batch = wave(root, tool, exe, flag, path, expected, workers, 16 // workers, args.api)
                    batches[tool].append(batch)
                    peak = max(peak, max(r[2] for r in batch))
                    time.sleep(.06)
                else:
                    continue
                break
            if any(len(w) != args.waves for w in batches.values()):
                report['skipped'].append(dict(case=name, workers=workers, reason='memory guard'))
                continue
            for tool, waves in batches.items():
                result = dict(case=name, tool=tool, workers=workers, **summarize(waves))
                report['rows'].append(result)
                print(name, workers, tool, result['successes'], result['throughput_per_s'], flush=True)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rustudio', type=Path, help='Actual executable, not a shell launcher')
    parser.add_argument('--api', type=Path)
    parser.add_argument('--blood', type=Path, default=ROOT / 'build' / 'bloodstudio')
    parser.add_argument('--private-place', type=Path)
    parser.add_argument('--expected-modules', type=int)
    parser.add_argument('--waves', type=int, default=2, choices=[2, 4])
    parser.add_argument('--output', type=Path, default=ROOT / 'build' / 'parallel.json')
    args = parser.parse_args()
    if sys.platform != 'linux':
        parser.error('Linux required')
    if bool(args.private_place) != (args.expected_modules is not None) or (args.expected_modules is not None and args.expected_modules < 1):
        parser.error('Supply --private-place and a positive --expected-modules together')
    args.blood = args.blood.resolve(strict=True)
    args.rustudio = args.rustudio.resolve(strict=True)
    if args.api:
        args.api = args.api.resolve(strict=True)
    with tempfile.TemporaryDirectory() as tmp:
        report = benchmark(args, Path(tmp))
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    if any(r['samples'] != r['successes'] for r in report['rows']):
        raise SystemExit('Some results failed validation. See report.')


if __name__ == '__main__':
    main()
