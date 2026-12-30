#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package a local, offline performance report. Optional input files stay private."""
import argparse
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE.parent / 'results'


def read(path):
    if path:
        return json.loads(path.read_text(encoding="utf-8"))


def generate(args):
    kernels = {key: {'blood': [], 'rust': []} for key in ('fixed_sim', 'grass_pack')}
    for run in ('release', 'repeat'):
        info = read(RESULTS / f'linux-x86_64-{run}.json')
        for key, group in kernels.items():
            for language in group:
                group[language].extend(info['cases'][key]['samples_ms'][language])
    data = dict(placeName=getattr(args, 'place_name', None), cpu=args.cpu, ram=args.ram, available=args.available, version=args.rustudio,
                kernels=kernels, load=read(args.parallel), cycles=read(args.cycles),
                play=read(args.play), team=read(args.team), gui=read(args.gui))
    # JSON goes in a non-executable script element, including any external labels.
    payload = json.dumps(data, ensure_ascii=False, allow_nan=False, separators=(',', ':'))
    page = (HERE / 'benchmark.html').read_text(encoding='utf-8')
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(page.replace('<!--RESULTS-->', payload.replace('<', r'\u003c')),
                           encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--parallel', type=Path, default=RESULTS / 'parallel-linux.json')
    for key in ['cycles', 'play', 'team', 'gui']:
        parser.add_argument('--' + key, type=Path)
    parser.add_argument('--place-name', help='Local label for the binary workload')
    parser.add_argument('--cpu', default='Intel Core i9-9900K')
    parser.add_argument('--rustudio', default='0.11.3')
    parser.add_argument('--ram', type=float, default=31.26)
    parser.add_argument('--available', type=float, default=10)
    parser.add_argument('--output', type=Path, default=HERE.parent / 'build' / 'Comparatif.html')
    generate(parser.parse_args())
