#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Validate a previously extracted official rustudio source archive without a Git checkout."""
import csv
import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]


def verify(source):
    with (ROOT / 'docs' / 'upstream-files.csv').open() as index:
        rows = list(csv.DictReader(index))
    if len(rows) != 925 or len(set(r['path'] for r in rows)) != len(rows):
        raise ValueError('Inventory count is inconsistent')
    for row in rows:
        path = source / row['path']
        data = path.read_bytes()
        blob = hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()
        if blob != row['git_blob_sha1'] or len(data) != int(row['bytes']):
            raise ValueError(f'Unexpected file content in {path}')
    core = source / 'crates/rustudio-core/src'
    modules = ROOT / 'modules'
    if (source / 'LICENSE').read_bytes() != (ROOT / 'LICENSE').read_bytes():
        raise ValueError('GPL text differs')
    if (core / 'fixed_sim.rs').read_bytes() != (modules / 'fixed_sim/rust/fixed_sim.rs').read_bytes():
        raise ValueError('Rust clock differs')
    constants = (core / 'mech.rs').read_text().splitlines()[516:519]
    if (modules / 'fixed_sim/rust/mech.rs').read_text().splitlines()[-3:] != constants:
        raise ValueError('Simulation constants differ')
    grass = (core / 'grass_pack.rs').read_text().partition('#[test]')[0]
    if not (modules / 'grass_pack/rust/grass_pack.rs').read_text().partition('#[test]')[0].endswith(grass):
        raise ValueError('Rust grass kernel differs')
    fixture = (source / 'tests/fixtures/grass/quantization.bin').read_bytes()
    if bytes.fromhex((modules / 'grass_pack/quantization.hex').read_text()) != fixture:
        raise ValueError('Grass input samples differ')
    print(f'{len(rows)} upstream Rust blobs verified. License, clock, grass and samples match.')


if __name__ == '__main__':
    verify(Path(sys.argv[1]))
