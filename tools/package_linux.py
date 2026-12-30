#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package a tested Linux build with corresponding sources and compiler notices."""
import argparse
import hashlib
from pathlib import Path
import subprocess
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
NAME = 'BloodStudio-Linux-x86_64.zip'
MEDIA = {'docs/media/BloodStudio.mp4', 'docs/media/preview.gif', 'docs/media/editor.mp4'}
NOTICES = ('LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt')


def package(notices, dest):
    files = subprocess.check_output(['git', 'ls-files', '-z'], cwd=ROOT).decode().split('\0')
    files = [p for p in files if p and not p.startswith('downloads/') and p not in MEDIA]
    files += ['build/bloodstudio', 'build/Comparatif.html', 'build/BloodStudio',
              'build/bloodstudio-luau', 'build/luau-source.zip']
    dest.mkdir(parents=True, exist_ok=True)
    target = dest / NAME

    def put(z, path, source):
        data = source.read_bytes()
        if path == 'README.md':
            data = data.replace(b'src="docs/media/preview.gif"',
                b'src="https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/preview.gif"')
        info = ZipInfo('BloodStudio/' + path, date_time=(2026, 12, 30, 0, 0, 0))
        info.create_system = 3
        info.external_attr = (0o100755 if source.stat().st_mode & 0o111 else 0o100644) << 16
        z.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)

    with ZipFile(target, 'w') as archive:
        for path in sorted(files):
            put(archive, path, ROOT / path)
        for name in NOTICES:
            put(archive, 'licenses/Blood/' + name, notices / name)
    checksum = hashlib.sha256(target.read_bytes()).hexdigest()
    (dest / 'SHA256SUMS').write_text(f'{checksum}  {NAME}\n')
    print(f'{target} · {target.stat().st_size} bytes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('notices', type=Path, help='Directory of the pinned Blood release')
    parser.add_argument('--dest', type=Path, default=ROOT / 'build' / 'dist')
    args = parser.parse_args()
    package(args.notices, args.dest)
